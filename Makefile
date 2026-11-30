EE_BIN = purplemayhem.elf
EE_OBJS = src/main.o
EE_LIBS = -lgskit -ldmakit -lmtap -lpad -ldebug -lc -lkernel

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
