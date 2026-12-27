ifeq ($(strip $(DEVKITPPC)),)
$(error "Please set DEVKITPPC in your environment. export DEVKITPPC=<path to>devkitPPC")
endif

include $(DEVKITPPC)/wii_rules

TARGET      := ultimate-spin-pack-wii
BUILD       := build
SOURCES     := source
INCLUDES    := include

VPATH       := $(SOURCES)

INCLUDE     := -I$(CURDIR)/$(INCLUDES) -I$(LIBOGC_INC) $(foreach dir,$(PORTLIBS),-I$(dir)/include)
LIBPATHS    := -L$(LIBOGC_LIB) $(foreach dir,$(PORTLIBS),-L$(dir)/lib)

CFLAGS      := -g -O2 -Wall $(MACHDEP) $(INCLUDE)
LDFLAGS     := -g $(MACHDEP) -Wl,-Map,$(notdir $@).map $(LIBPATHS)
LIBS    := -lgrrlib -lpngu -ljpeg -lfreetype -lpng -lbz2 -lbrotlidec -lbrotlicommon -lz -lfat -lwiiuse -lbte -lvorbisidec -logg -lasnd -logc -lm

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export OFILES := $(CFILES:.c=.o)

all: $(TARGET).dol

$(TARGET).dol: $(TARGET).elf
	elf2dol $< $@

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -fr $(BUILD) $(OFILES) $(TARGET).elf $(TARGET).dol
