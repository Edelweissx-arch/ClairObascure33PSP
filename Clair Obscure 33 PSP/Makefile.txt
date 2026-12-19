# ============================================================================
# Makefile — сборка Clair Obscur: Expedition 33 (PSP demake). ПОЛНАЯ ИГРА.
#
# ЧТО ИЗМЕНИЛОСЬ:
#   Включён флаг CO_MODULES_READY — main.c теперь вызывает настоящие модули
#   вместо загрузочной оболочки этапа 1.
#
# КОМАНДЫ:
#   make          — собрать EBOOT.PBP
#   make clean    — очистить
#   make rebuild  — пересобрать с нуля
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

CFLAGS   = -O2 -G0 -Wall -fno-strict-aliasing
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS  = $(CFLAGS)

# --- ПОЛНАЯ ИГРА: все модули этапов 2-8 подключены ---------------------------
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
ifneq ($(wildcard assets/snd0.at3),)
PSP_EBOOT_SND0 = assets/snd0.at3
endif

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

.PHONY: rebuild folders

rebuild:
	$(MAKE) clean
	$(MAKE) all

folders:
	mkdir -p assets/sprites assets/tilemaps assets/audio assets/data tools