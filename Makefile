TARGET = EBOOT
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -Wextra
ASFLAGS = $(CFLAGS)
LIBS = -lpspaudio -lpsprtc -lpspgu -lpspge -lpspdisplay -lpspctrl -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Return to the Crystal Palace
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
