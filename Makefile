#---------------------------------------------------------------------------------------------------------------------
# GBA-SPIRE: A Slay the Spire clone for Game Boy Advance
# Built with Butano engine (https://github.com/GValiente/butano)
#---------------------------------------------------------------------------------------------------------------------
TARGET      	:=  gba_spire
BUILD       	:=  build
LIBBUTANO   	:=  ../butano/butano
PYTHON      	:=  python3
SOURCES     	:=  src ../butano/common/src
INCLUDES    	:=  include ../butano/common/include
DATA        	:=
GRAPHICS    	:=  graphics ../butano/common/graphics
AUDIO       	:=  audio
AUDIOBACKEND	:=  maxmod
AUDIOTOOL		:=  
DMGAUDIO    	:=  dmg_audio
DMGAUDIOBACKEND	:=  default
ROMTITLE    	:=  GBA SPIRE
ROMCODE     	:=  GSPR
USERFLAGS   	:=  
USERCXXFLAGS	:=  
USERASFLAGS 	:=  
USERLDFLAGS 	:=  
USERLIBDIRS 	:=  
USERLIBS    	:=  
DEFAULTLIBS 	:=  
STACKTRACE		:=	
USERBUILD   	:=  
EXTTOOL     	:=  

#---------------------------------------------------------------------------------------------------------------------
# Export absolute butano path:
#---------------------------------------------------------------------------------------------------------------------
ifndef LIBBUTANOABS
	export LIBBUTANOABS	:=	$(realpath $(LIBBUTANO))
endif

#---------------------------------------------------------------------------------------------------------------------
# Include main makefile:
#---------------------------------------------------------------------------------------------------------------------
include $(LIBBUTANOABS)/butano.mak
