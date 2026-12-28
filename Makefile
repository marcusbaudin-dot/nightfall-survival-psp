TARGET = EBOOT
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -Wextra
ASFLAGS = $(CFLAGS)
LIBS = -lpspaudio -lpsprtc -lpspgu -lpspge -lpspdisplay -lpspctrl -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Return to the Crystal Palace
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
