#ifndef GS_MAP_H
#define GS_MAP_H

#include "bn_vector.h"
#include "bn_array.h"
#include "gs_rng.h"
#include "gs_enemy.h"

namespace gs
{

// Node types on the map
enum class map_node_type
{
    EMPTY,
    MONSTER,
    ELITE,
    REST,
    SHOP,
    EVENT,
    TREASURE,
    BOSS
};

// A single node on the map
struct map_node
{
    map_node_type type = map_node_type::EMPTY;
    bool visited = false;
    bool accessible = false;
    bool exists = false;        // whether this node is part of the map

    // Edges: which columns in the NEXT row this node connects to
    // Up to 3 children (usually 1-2)
    bn::array<int, 3> children;     // column indices, -1 = unused
    int num_children = 0;

    // Enemies at this node (up to 3)
    bn::array<enemy_type, 3> encounters;
    int num_encounters = 1;

    void clear()
    {
        type = map_node_type::EMPTY;
        visited = false;
        accessible = false;
        exists = false;
        children.fill(-1);
        num_children = 0;
        encounters.fill(enemy_type::JAW_WORM);
        num_encounters = 1;
    }

    void add_child(int col)
    {
        if(num_children < 3)
        {
            // Don't add duplicates
            for(int i = 0; i < num_children; ++i)
                if(children[i] == col) return;
            children[num_children] = col;
            num_children++;
        }
    }

    bool has_child(int col) const
    {
        for(int i = 0; i < num_children; ++i)
            if(children[i] == col) return true;
        return false;
    }
};

// Map dimensions
constexpr int MAP_ROWS = 15;        // 15 floors per act
constexpr int MAP_COLS = 7;         // up to 7 nodes per floor

// The full map structure
struct game_map
{
    bn::array<bn::array<map_node, MAP_COLS>, MAP_ROWS> nodes;
    int current_row = -1;
    int current_col = 0;

    void generate(rng& random, int act = 1, int ascension = 0)
    {
        // Clear all nodes
        for(int r = 0; r < MAP_ROWS; ++r)
            for(int c = 0; c < MAP_COLS; ++c)
                nodes[r][c].clear();

        // ============================================================
        // Step 1: Place nodes on each floor (2-4 per floor)
        // ============================================================

        // Row 0: 3-4 starting nodes spread across the width
        {
            int count = 3 + random.next_int(2); // 3 or 4
            place_nodes_on_row(0, count, random);
            // All row 0 nodes are monsters
            for(int c = 0; c < MAP_COLS; ++c)
                if(nodes[0][c].exists)
                    nodes[0][c].type = map_node_type::MONSTER;
        }

        // Rows 1-13: variable node count
        for(int r = 1; r < MAP_ROWS - 1; ++r)
        {
            int count;
            if(r == 7) // rest floor: fewer nodes
                count = 2 + random.next_int(2); // 2-3
            else if(r == 4 || r == 10) // elite floors
                count = 2 + random.next_int(2); // 2-3
            else
                count = 2 + random.next_int(3); // 2-4
            place_nodes_on_row(r, count, random);
        }

        // Row 14 (boss): single node in the center
        nodes[MAP_ROWS - 1][3].exists = true;
        nodes[MAP_ROWS - 1][3].type = map_node_type::BOSS;

        // ============================================================
        // Step 2: Generate paths (edges between floors)
        // Like real StS: each node connects to 1-2 nodes in next row
        // Paths should not cross each other
        // ============================================================
        for(int r = 0; r < MAP_ROWS - 1; ++r)
        {
            generate_edges(r, random);
        }

        // ============================================================
        // Step 3: Remove orphan nodes (no parent edge pointing to them)
        // Skip row 0 (always accessible)
        // ============================================================
        for(int r = 1; r < MAP_ROWS; ++r)
        {
            for(int c = 0; c < MAP_COLS; ++c)
            {
                if(!nodes[r][c].exists) continue;
                // Check if any node in previous row has an edge to this node
                bool has_parent = false;
                for(int pc = 0; pc < MAP_COLS; ++pc)
                {
                    if(nodes[r-1][pc].exists && nodes[r-1][pc].has_child(c))
                    {
                        has_parent = true;
                        break;
                    }
                }
                if(!has_parent && r < MAP_ROWS - 1)
                {
                    nodes[r][c].exists = false;
                    nodes[r][c].type = map_node_type::EMPTY;
                }
            }
        }

        // Ensure boss node has at least one parent
        // (force closest existing node in row 13 to connect)
        {
            bool boss_has_parent = false;
            for(int c = 0; c < MAP_COLS; ++c)
            {
                if(nodes[MAP_ROWS - 2][c].exists && nodes[MAP_ROWS - 2][c].has_child(3))
                {
                    boss_has_parent = true;
                    break;
                }
            }
            if(!boss_has_parent)
            {
                // Find closest existing node in row 13
                int best = -1;
                int best_dist = 99;
                for(int c = 0; c < MAP_COLS; ++c)
                {
                    if(nodes[MAP_ROWS - 2][c].exists)
                    {
                        int d = (c > 3) ? (c - 3) : (3 - c);
                        if(d < best_dist) { best = c; best_dist = d; }
                    }
                }
                if(best >= 0)
                    nodes[MAP_ROWS - 2][best].add_child(3);
            }
        }

        // ============================================================
        // Step 4: Assign node types
        // ============================================================
        for(int r = 1; r < MAP_ROWS - 1; ++r)
        {
            for(int c = 0; c < MAP_COLS; ++c)
            {
                if(!nodes[r][c].exists) continue;

                int roll = random.next_int(100);

                if(r == MAP_ROWS - 2) // row before boss: ALWAYS rest sites
                {
                    nodes[r][c].type = map_node_type::REST;
                }
                else if(r == 7) // mid-act rest
                {
                    nodes[r][c].type = map_node_type::REST;
                }
                else if(r == 4 || r == 10) // elite floors
                {
                    int elite_chance = (ascension >= 3) ? 55 : 40;
                    if(roll < elite_chance)
                        nodes[r][c].type = map_node_type::ELITE;
                    else
                        nodes[r][c].type = map_node_type::MONSTER;
                }
                else
                {
                    if(roll < 50)
                        nodes[r][c].type = map_node_type::MONSTER;
                    else if(roll < 65)
                        nodes[r][c].type = map_node_type::EVENT;
                    else if(roll < 78)
                        nodes[r][c].type = map_node_type::REST;
                    else if(roll < 86)
                        nodes[r][c].type = map_node_type::TREASURE;
                    else if(roll < 93)
                        nodes[r][c].type = map_node_type::SHOP;
                    else
                        nodes[r][c].type = map_node_type::MONSTER;
                }
            }
        }

        // ============================================================
        // Step 5: Assign encounters
        // ============================================================
        for(int r = 0; r < MAP_ROWS; ++r)
        {
            for(int c = 0; c < MAP_COLS; ++c)
            {
                if(!nodes[r][c].exists) continue;
                if(nodes[r][c].type == map_node_type::BOSS)
                    assign_boss(nodes[r][c], random, act);
                else
                    assign_encounter(nodes[r][c], r, random, act);
            }
        }

        current_row = -1;
        current_col = 3; // start cursor in middle

        // All row 0 existing nodes are accessible at start
        update_accessibility();
    }

    // Move to a node
    bool move_to(int row, int col)
    {
        if(row < 0 || row >= MAP_ROWS) return false;
        if(col < 0 || col >= MAP_COLS) return false;
        if(!nodes[row][col].accessible) return false;
        if(!nodes[row][col].exists) return false;

        current_row = row;
        current_col = col;
        nodes[row][col].visited = true;

        update_accessibility();
        return true;
    }

    // Update which nodes in the next row are accessible
    void update_accessibility()
    {
        for(int r = 0; r < MAP_ROWS; ++r)
            for(int c = 0; c < MAP_COLS; ++c)
                nodes[r][c].accessible = false;

        if(current_row < 0)
        {
            // Haven't started: all existing row 0 nodes are accessible
            for(int c = 0; c < MAP_COLS; ++c)
                if(nodes[0][c].exists)
                    nodes[0][c].accessible = true;
            return;
        }

        // Only nodes that the current node has edges to are accessible
        const map_node& cur = nodes[current_row][current_col];
        int next_row = current_row + 1;
        if(next_row >= MAP_ROWS) return;

        for(int i = 0; i < cur.num_children; ++i)
        {
            int child_col = cur.children[i];
            if(child_col >= 0 && child_col < MAP_COLS && nodes[next_row][child_col].exists)
            {
                nodes[next_row][child_col].accessible = true;
            }
        }
    }

    map_node* current_node()
    {
        if(current_row < 0 || current_row >= MAP_ROWS) return nullptr;
        return &nodes[current_row][current_col];
    }

    // Check if there's an edge from (r, c) to (r+1, child_col)
    bool has_edge(int r, int c, int child_col) const
    {
        if(r < 0 || r >= MAP_ROWS - 1) return false;
        if(c < 0 || c >= MAP_COLS) return false;
        return nodes[r][c].exists && nodes[r][c].has_child(child_col);
    }

private:

    // ============================================================
    // Place N nodes spread across a row
    // ============================================================
    void place_nodes_on_row(int row, int count, rng& random)
    {
        if(count > MAP_COLS) count = MAP_COLS;

        // Strategy: divide the row into sections and place one node per section
        // This ensures nodes are spread out
        if(count <= 0) return;

        // Simple approach: pick 'count' unique columns, biased toward spread
        bool used[MAP_COLS] = {};
        int placed = 0;

        // First, try evenly spaced positions
        int spacing = MAP_COLS / count;
        if(spacing < 1) spacing = 1;
        int offset = random.next_int(spacing);

        for(int i = 0; i < count && placed < count; ++i)
        {
            int col = offset + i * spacing;
            if(col >= MAP_COLS) col = MAP_COLS - 1;
            // Jitter by -1 to +1
            int jitter = random.next_int(3) - 1;
            col += jitter;
            if(col < 0) col = 0;
            if(col >= MAP_COLS) col = MAP_COLS - 1;
            if(!used[col])
            {
                used[col] = true;
                nodes[row][col].exists = true;
                placed++;
            }
        }

        // If we didn't place enough (due to collisions), fill gaps
        for(int c = 0; c < MAP_COLS && placed < count; ++c)
        {
            if(!used[c])
            {
                used[c] = true;
                nodes[row][c].exists = true;
                placed++;
            }
        }
    }

    // ============================================================
    // Generate edges between row r and row r+1
    // Each existing node in row r connects to 1-2 nodes in row r+1
    // Paths should not cross (if node A is left of node B,
    // A's rightmost child should be <= B's leftmost child)
    // ============================================================
    void generate_edges(int r, rng& random)
    {
        if(r >= MAP_ROWS - 1) return;

        // Collect existing nodes in this row and next row
        int this_cols[MAP_COLS];
        int this_count = 0;
        int next_cols[MAP_COLS];
        int next_count = 0;

        for(int c = 0; c < MAP_COLS; ++c)
        {
            if(nodes[r][c].exists)
                this_cols[this_count++] = c;
            if(nodes[r+1][c].exists)
                next_cols[next_count++] = c;
        }

        if(this_count == 0 || next_count == 0) return;

        // Special case: boss row — all nodes connect to the single boss
        if(r == MAP_ROWS - 2)
        {
            for(int i = 0; i < this_count; ++i)
                nodes[r][this_cols[i]].add_child(next_cols[0]);
            return;
        }

        // For each node in this row, find the nearest node(s) in next row
        // and connect. Ensure every next-row node has at least one parent.
        // Strategy:
        // 1) Each this-row node connects to its nearest next-row node
        // 2) If a this-row node is between two next-row nodes, it may connect to both
        // 3) Ensure no orphans in next row

        // First pass: each parent connects to nearest child
        for(int i = 0; i < this_count; ++i)
        {
            int pc = this_cols[i];
            int best = -1;
            int best_dist = 99;
            for(int j = 0; j < next_count; ++j)
            {
                int nc = next_cols[j];
                int d = (nc > pc) ? (nc - pc) : (pc - nc);
                if(d < best_dist) { best = nc; best_dist = d; }
            }
            if(best >= 0)
                nodes[r][pc].add_child(best);

            // 50% chance to also connect to second-nearest (if close enough)
            if(best_dist <= 2 && random.next_int(100) < 50)
            {
                int second = -1;
                int second_dist = 99;
                for(int j = 0; j < next_count; ++j)
                {
                    int nc = next_cols[j];
                    if(nc == best) continue;
                    int d = (nc > pc) ? (nc - pc) : (pc - nc);
                    if(d < second_dist && d <= 2) { second = nc; second_dist = d; }
                }
                if(second >= 0)
                    nodes[r][pc].add_child(second);
            }
        }

        // Second pass: ensure every next-row node has at least one parent
        for(int j = 0; j < next_count; ++j)
        {
            int nc = next_cols[j];
            bool has_parent = false;
            for(int i = 0; i < this_count; ++i)
            {
                if(nodes[r][this_cols[i]].has_child(nc))
                {
                    has_parent = true;
                    break;
                }
            }
            if(!has_parent)
            {
                // Connect nearest parent to this orphan
                int best = -1;
                int best_dist = 99;
                for(int i = 0; i < this_count; ++i)
                {
                    int pc = this_cols[i];
                    int d = (nc > pc) ? (nc - pc) : (pc - nc);
                    if(d < best_dist) { best = this_cols[i]; best_dist = d; }
                }
                if(best >= 0)
                    nodes[r][best].add_child(nc);
            }
        }

        // Third pass: remove crossing edges
        // Sort parents left to right, ensure no crossing
        // If parent A (col=2) -> child col=5, and parent B (col=4) -> child col=1,
        // that's a cross. Remove the longer edge.
        for(int i = 0; i < this_count - 1; ++i)
        {
            for(int j = i + 1; j < this_count; ++j)
            {
                int pa = this_cols[i]; // left parent
                int pb = this_cols[j]; // right parent
                // Check all edge pairs for crossing
                for(int ci = 0; ci < nodes[r][pa].num_children; ++ci)
                {
                    for(int cj = 0; cj < nodes[r][pb].num_children; ++cj)
                    {
                        int ca = nodes[r][pa].children[ci];
                        int cb = nodes[r][pb].children[cj];
                        if(ca < 0 || cb < 0) continue;
                        // Cross: left parent goes right of right parent's child
                        if(ca > cb)
                        {
                            // Remove the longer edge
                            int da = (ca > pa) ? (ca - pa) : (pa - ca);
                            int db = (cb > pb) ? (cb - pb) : (pb - cb);
                            if(da >= db)
                            {
                                // Remove edge pa->ca if pa has another child
                                if(nodes[r][pa].num_children > 1)
                                {
                                    nodes[r][pa].children[ci] = nodes[r][pa].children[nodes[r][pa].num_children - 1];
                                    nodes[r][pa].children[nodes[r][pa].num_children - 1] = -1;
                                    nodes[r][pa].num_children--;
                                    ci--; // re-check this index
                                    break;
                                }
                            }
                            else
                            {
                                if(nodes[r][pb].num_children > 1)
                                {
                                    nodes[r][pb].children[cj] = nodes[r][pb].children[nodes[r][pb].num_children - 1];
                                    nodes[r][pb].children[nodes[r][pb].num_children - 1] = -1;
                                    nodes[r][pb].num_children--;
                                    cj--;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // ============================================================
    // Boss assignment per act
    // ============================================================
    void assign_boss(map_node& node, rng& random, int act)
    {
        node.num_encounters = 1;
        node.encounters.fill(enemy_type::JAW_WORM);

        switch(act)
        {
        case 1:
        {
            int roll = random.next_int(3);
            if(roll == 0)      node.encounters[0] = enemy_type::SLIME_BOSS;
            else if(roll == 1) node.encounters[0] = enemy_type::THE_GUARDIAN;
            else               node.encounters[0] = enemy_type::HEXAGHOST;
            break;
        }
        case 2:
        {
            int roll = random.next_int(3);
            if(roll == 0)      node.encounters[0] = enemy_type::CHAMP;
            else if(roll == 1) node.encounters[0] = enemy_type::COLLECTOR;
            else               node.encounters[0] = enemy_type::AUTOMATON;
            break;
        }
        case 3:
        default:
        {
            int roll = random.next_int(3);
            if(roll == 0)
                node.encounters[0] = enemy_type::AWAKENED_ONE;
            else if(roll == 1)
                node.encounters[0] = enemy_type::TIME_EATER;
            else
            {
                node.encounters[0] = enemy_type::DONU;
                node.encounters[1] = enemy_type::DECA;
                node.num_encounters = 2;
            }
            break;
        }
        }
    }

    // ============================================================
    // Encounter assignment per act
    // ============================================================
    void assign_encounter(map_node& node, int row, rng& random, int act)
    {
        node.encounters.fill(enemy_type::JAW_WORM);
        node.num_encounters = 1;

        if(node.type == map_node_type::MONSTER)
        {
            switch(act)
            {
            case 1: assign_act1_monster(node, row, random); break;
            case 2: assign_act2_monster(node, row, random); break;
            case 3: assign_act3_monster(node, row, random); break;
            default: assign_act1_monster(node, row, random); break;
            }
        }
        else if(node.type == map_node_type::ELITE)
        {
            switch(act)
            {
            case 1: assign_act1_elite(node, random); break;
            case 2: assign_act2_elite(node, random); break;
            case 3: assign_act3_elite(node, random); break;
            default: assign_act1_elite(node, random); break;
            }
        }
    }

    // ============================================================
    // ACT 1 encounters
    // ============================================================
    void assign_act1_monster(map_node& node, int row, rng& random)
    {
        if(row < 3)
        {
            int roll = random.next_int(8);
            switch(roll)
            {
            case 0: node.encounters[0] = enemy_type::JAW_WORM; node.num_encounters = 1; break;
            case 1: node.encounters[0] = enemy_type::CULTIST; node.num_encounters = 1; break;
            case 2:
                node.encounters[0] = enemy_type::LOUSE_RED;
                node.encounters[1] = enemy_type::LOUSE_GREEN;
                node.num_encounters = 2;
                break;
            case 3:
                node.encounters[0] = enemy_type::SMALL_SLIME;
                node.encounters[1] = enemy_type::SMALL_SLIME;
                node.num_encounters = 2;
                break;
            case 4: node.encounters[0] = enemy_type::FUNGI_BEAST; node.num_encounters = 1; break;
            default:
                node.encounters[0] = static_cast<enemy_type>(
                    static_cast<int>(enemy_type::LOUSE_RED) + random.next_int(2));
                node.num_encounters = 1;
                break;
            }
        }
        else if(row < 8)
        {
            int roll = random.next_int(8);
            switch(roll)
            {
            case 0:
                node.encounters[0] = enemy_type::JAW_WORM; node.encounters[1] = enemy_type::CULTIST;
                node.num_encounters = 2; break;
            case 1:
                node.encounters[0] = enemy_type::LOUSE_RED; node.encounters[1] = enemy_type::LOUSE_GREEN;
                node.encounters[2] = enemy_type::LOUSE_RED; node.num_encounters = 3; break;
            case 2:
                node.encounters[0] = enemy_type::CULTIST; node.encounters[1] = enemy_type::CULTIST;
                node.num_encounters = 2; break;
            case 3:
                node.encounters[0] = enemy_type::JAW_WORM; node.encounters[1] = enemy_type::LOUSE_RED;
                node.encounters[2] = enemy_type::LOUSE_GREEN; node.num_encounters = 3; break;
            case 4:
                node.encounters[0] = enemy_type::FUNGI_BEAST; node.encounters[1] = enemy_type::FUNGI_BEAST;
                node.num_encounters = 2; break;
            case 5:
                node.encounters[0] = enemy_type::SMALL_SLIME; node.encounters[1] = enemy_type::SMALL_SLIME;
                node.encounters[2] = enemy_type::FUNGI_BEAST; node.num_encounters = 3; break;
            default:
                node.encounters[0] = static_cast<enemy_type>(random.next_int(4));
                node.num_encounters = 1; break;
            }
        }
        else
        {
            int roll = random.next_int(6);
            switch(roll)
            {
            case 0:
                node.encounters[0] = enemy_type::JAW_WORM; node.encounters[1] = enemy_type::JAW_WORM;
                node.num_encounters = 2; break;
            case 1:
                node.encounters[0] = enemy_type::CULTIST; node.encounters[1] = enemy_type::CULTIST;
                node.encounters[2] = enemy_type::CULTIST; node.num_encounters = 3; break;
            case 2:
                node.encounters[0] = enemy_type::JAW_WORM; node.encounters[1] = enemy_type::CULTIST;
                node.encounters[2] = enemy_type::LOUSE_RED; node.num_encounters = 3; break;
            case 3:
                node.encounters[0] = enemy_type::JAW_WORM; node.encounters[1] = enemy_type::JAW_WORM;
                node.encounters[2] = enemy_type::CULTIST; node.num_encounters = 3; break;
            case 4:
                node.encounters[0] = enemy_type::FUNGI_BEAST; node.encounters[1] = enemy_type::FUNGI_BEAST;
                node.encounters[2] = enemy_type::FUNGI_BEAST; node.num_encounters = 3; break;
            default:
                node.encounters[0] = static_cast<enemy_type>(random.next_int(4));
                node.encounters[1] = static_cast<enemy_type>(random.next_int(4));
                node.num_encounters = 2; break;
            }
        }
    }

    void assign_act1_elite(map_node& node, rng& random)
    {
        int roll = random.next_int(4);
        switch(roll)
        {
        case 0: node.encounters[0] = enemy_type::GREMLIN_NOB; node.num_encounters = 1; break;
        case 1: node.encounters[0] = enemy_type::LAGAVULIN; node.num_encounters = 1; break;
        default:
            node.encounters[0] = enemy_type::SENTRY; node.encounters[1] = enemy_type::SENTRY;
            node.encounters[2] = enemy_type::SENTRY; node.num_encounters = 3; break;
        }
    }

    // ============================================================
    // ACT 2 encounters
    // ============================================================
    void assign_act2_monster(map_node& node, int row, rng& random)
    {
        if(row < 3)
        {
            int roll = random.next_int(6);
            switch(roll)
            {
            case 0: node.encounters[0] = enemy_type::CHOSEN; node.num_encounters = 1; break;
            case 1:
                node.encounters[0] = enemy_type::BYRD; node.encounters[1] = enemy_type::BYRD;
                node.num_encounters = 2; break;
            case 2: node.encounters[0] = enemy_type::SPHERIC_GUARDIAN; node.num_encounters = 1; break;
            case 3: node.encounters[0] = enemy_type::SHELLED_PARASITE; node.num_encounters = 1; break;
            default: node.encounters[0] = enemy_type::SNECKO; node.num_encounters = 1; break;
            }
        }
        else if(row < 8)
        {
            int roll = random.next_int(6);
            switch(roll)
            {
            case 0:
                node.encounters[0] = enemy_type::CHOSEN; node.encounters[1] = enemy_type::BYRD;
                node.num_encounters = 2; break;
            case 1:
                node.encounters[0] = enemy_type::BYRD; node.encounters[1] = enemy_type::BYRD;
                node.encounters[2] = enemy_type::BYRD; node.num_encounters = 3; break;
            case 2:
                node.encounters[0] = enemy_type::SNECKO; node.encounters[1] = enemy_type::CHOSEN;
                node.num_encounters = 2; break;
            case 3:
                node.encounters[0] = enemy_type::SHELLED_PARASITE; node.encounters[1] = enemy_type::SHELLED_PARASITE;
                node.num_encounters = 2; break;
            default:
                node.encounters[0] = enemy_type::SPHERIC_GUARDIAN; node.encounters[1] = enemy_type::CHOSEN;
                node.num_encounters = 2; break;
            }
        }
        else
        {
            int roll = random.next_int(5);
            switch(roll)
            {
            case 0:
                node.encounters[0] = enemy_type::CHOSEN; node.encounters[1] = enemy_type::CHOSEN;
                node.num_encounters = 2; break;
            case 1:
                node.encounters[0] = enemy_type::SNECKO; node.encounters[1] = enemy_type::BYRD;
                node.encounters[2] = enemy_type::BYRD; node.num_encounters = 3; break;
            case 2: node.encounters[0] = enemy_type::BOOK_OF_STABBING; node.num_encounters = 1; break;
            case 3:
                node.encounters[0] = enemy_type::SHELLED_PARASITE; node.encounters[1] = enemy_type::CHOSEN;
                node.encounters[2] = enemy_type::BYRD; node.num_encounters = 3; break;
            default:
                node.encounters[0] = enemy_type::SPHERIC_GUARDIAN; node.encounters[1] = enemy_type::SPHERIC_GUARDIAN;
                node.num_encounters = 2; break;
            }
        }
    }

    void assign_act2_elite(map_node& node, rng& random)
    {
        int roll = random.next_int(3);
        switch(roll)
        {
        case 0:
            node.encounters[0] = enemy_type::GREMLIN_LEADER; node.encounters[1] = enemy_type::SMALL_SLIME;
            node.encounters[2] = enemy_type::SMALL_SLIME; node.num_encounters = 3; break;
        case 1:
            node.encounters[0] = enemy_type::SLAVERS; node.encounters[1] = enemy_type::SLAVERS;
            node.num_encounters = 2; break;
        default:
            node.encounters[0] = enemy_type::BOOK_OF_STABBING_ELITE; node.num_encounters = 1; break;
        }
    }

    // ============================================================
    // ACT 3 encounters
    // ============================================================
    void assign_act3_monster(map_node& node, int row, rng& random)
    {
        if(row < 3)
        {
            int roll = random.next_int(5);
            switch(roll)
            {
            case 0: node.encounters[0] = enemy_type::ORB_WALKER; node.num_encounters = 1; break;
            case 1: node.encounters[0] = enemy_type::WRITHING_MASS; node.num_encounters = 1; break;
            case 2:
                node.encounters[0] = enemy_type::ORB_WALKER; node.encounters[1] = enemy_type::ORB_WALKER;
                node.num_encounters = 2; break;
            default:
                node.encounters[0] = enemy_type::CHOSEN; node.encounters[1] = enemy_type::ORB_WALKER;
                node.num_encounters = 2; break;
            }
        }
        else if(row < 8)
        {
            int roll = random.next_int(5);
            switch(roll)
            {
            case 0:
                node.encounters[0] = enemy_type::WRITHING_MASS; node.encounters[1] = enemy_type::ORB_WALKER;
                node.num_encounters = 2; break;
            case 1:
                node.encounters[0] = enemy_type::ORB_WALKER; node.encounters[1] = enemy_type::ORB_WALKER;
                node.encounters[2] = enemy_type::ORB_WALKER; node.num_encounters = 3; break;
            case 2: node.encounters[0] = enemy_type::TRANSIENT; node.num_encounters = 1; break;
            default: node.encounters[0] = enemy_type::WRITHING_MASS; node.num_encounters = 1; break;
            }
        }
        else
        {
            int roll = random.next_int(4);
            switch(roll)
            {
            case 0:
                node.encounters[0] = enemy_type::WRITHING_MASS; node.encounters[1] = enemy_type::WRITHING_MASS;
                node.num_encounters = 2; break;
            case 1:
                node.encounters[0] = enemy_type::ORB_WALKER; node.encounters[1] = enemy_type::ORB_WALKER;
                node.encounters[2] = enemy_type::WRITHING_MASS; node.num_encounters = 3; break;
            default: node.encounters[0] = enemy_type::REPTOMANCER; node.num_encounters = 1; break;
            }
        }
    }

    void assign_act3_elite(map_node& node, rng& random)
    {
        int roll = random.next_int(3);
        switch(roll)
        {
        case 0: node.encounters[0] = enemy_type::GIANT_HEAD; node.num_encounters = 1; break;
        case 1: node.encounters[0] = enemy_type::NEMESIS; node.num_encounters = 1; break;
        default:
            node.encounters[0] = enemy_type::REPTOMANCER; node.encounters[1] = enemy_type::ORB_WALKER;
            node.num_encounters = 2; break;
        }
    }
};

} // namespace gs

#endif // GS_MAP_H
