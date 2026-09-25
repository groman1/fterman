PROGNAME := fterman

CFLAGS := -Wall -Werror -Wextra -Wno-restrict -Wno-array-bounds
LDFLAGS :=

RM := rm -f
INSTALL := install

OBJECTFILES := $(patsubst src/%.c, src/%.o, $(wildcard src/*.c))

main: CFLAGS += -O2
main: LDFLAGS += -O2
main: $(PROGNAME)

sanitizer: LDFLAGS := -fsanitize=address
sanitizer: debug

debug: CFLAGS += -g
debug: CFLAGS += -DDEBUG
debug: LDFLAGS += -g
debug: $(PROGNAME)

$(PROGNAME):
$(PROGNAME): info build

info:
	@$(info Building with:)
	@$(info CFLAGS := $(CFLAGS))
	@$(info LDFLAGS := $(LDFLAGS))

build: $(OBJECTFILES)
build: link

link: $(OBJECTFILES)
	@$(info LD $(PROGNAME))
	@$(CC) $^ $(LDFLAGS) -o $(PROGNAME)

src/%.o: src/%.c
	@$(info CC $<)
	@$(CC) -c $< $(CFLAGS) -o $@

clean: FILELIST := $(wildcard src/*.o) $(wildcard $(PROGNAME))
clean:
	@$(info RM $(FILELIST))
	@$(RM) $(wildcard src/*.o) $(PROGNAME)
	

install:
	@$(info INSTALL $(PROGNAME))
	@$(INSTALL) $(PROGNAME) /bin/
