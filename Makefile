# ============================================================================
# Makefile — сборка Clair Obscur: Expedition 33 (PSP demake).
# Версия без собственных recipe-строк: табы не нужны.
# Флаги подобраны под GCC 15 в контейнере pspdev/pspdev.
# ============================================================================

TARGET = clair_obscur

C_SRCS := $(wildcard src/*.c) $(wildcard src/*/*.c)
OBJS   := $(C_SRCS:.c=.o)

INCDIR = src \
         src/game \
         src/graphics \
         src/audio \
         src/input \
         src/battle \
         src/world \
         src/ui \
         src/save \
         src/utils

CFLAGS = -O2 -G0 -Wall -std=gnu99 -fno-strict-aliasing
CFLAGS += -Wno-error=implicit-function-declaration
CFLAGS += -Wno-error=implicit-int
CFLAGS += -Wno-error=int-conversion
CFLAGS += -Wno-error=incompatible-pointer-types
CFLAGS += -Wno-error=return-mismatch
CFLAGS += -Wno-comment
CFLAGS += -Wno-unused-variable
CFLAGS += -Wno-unused-function

CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS  = $(CFLAGS)

CFLAGS += -DCO_MODULES_READY

LIBDIR =
LDFLAGS =
LIBS = -lpspgu -lpspge -lpspdisplay -lpspctrl \
       -lpspaudio -lpspaudiolib -lpsprtc -lpsppower -lpsputility \
       -lpspdebug -lm -lpspsdk -lc -lpspuser -lpspkernel

EXTRA_TARGETS   = EBOOT.PBP
PSP_EBOOT_TITLE = Clair Obscur Expedition 33
PSP_FW_VERSION  = 660

ifneq ($(wildcard assets/icon0.png),)
PSP_EBOOT_ICON = assets/icon0.png
endif
ifneq ($(wildcard assets/pic1.png),)
PSP_EBOOT_PIC1 = assets/pic1.png
endif

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
