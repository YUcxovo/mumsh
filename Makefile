CC ?= clang-18
CFLAGS ?= -std=gnu17 -O2 -Wall -Wextra -Werror -pedantic -Wno-unused-result -Wconversion -Wvla -Iinclude
MUMSH_SRC = $(wildcard src/*.c)
MUMSH = mumsh
MUMSH_ASAN = mumsh_asan
MUMSH_ASAN_FLAGS = -DDEBUG -g -fsanitize=address -fno-omit-frame-pointer -fno-sanitize-recover=all
MUMSH_UBSAN = mumsh_ubsan
MUMSHUBSAN_FLAGS = -DDEBUG -g -fsanitize=undefined,integer,bounds,float-divide-by-zero,implicit-conversion,float-cast-overflow,nullability -fno-omit-frame-pointer -fno-sanitize-recover=all
MUMSH_MSAN = mumsh_msan
MUMSHMSAN_FLAGS = -DDEBUG -g -fsanitize=memory -fno-omit-frame-pointer -fsanitize-memory-track-origins -fPIE -pie
.PHONY: all clean run asan ubsan msan sanitize-all lint static qa

all: $(MUMSH)
	@echo mumsh successfully constructed

$(MUMSH): $(MUMSH_SRC)
	$(CC) $(CFLAGS) -o $(MUMSH) $(MUMSH_SRC)

$(MUMSH_ASAN) : $(MUMSH_SRC)
	$(CC) $(CFLAGS) $(MUMSH_ASAN_FLAGS) -o $(MUMSH_ASAN) $(MUMSH_SRC)

$(MUMSH_UBSAN) : $(MUMSH_SRC)
	$(CC) $(CFLAGS) $(MUMSHUBSAN_FLAGS) -o $(MUMSH_UBSAN) $(MUMSH_SRC)

$(MUMSH_MSAN) : $(MUMSH_SRC)
	$(CC) $(CFLAGS) $(MUMSHMSAN_FLAGS) -o $(MUMSH_MSAN) $(MUMSH_SRC)

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(RM) *.o *.a *~ $(MUMSH) $(MUMSH_ASAN) $(MUMSH_UBSAN) $(MUMSH_MSAN)

run: $(MUMSH)
	./$(MUMSH)

asan: $(MUMSH_ASAN)
	@echo Built $(MUMSH_ASAN)

ubsan: $(MUMSH_UBSAN)
	@echo Built $(MUMSH_UBSAN)

msan: $(MUMSH_MSAN)
	@echo Built $(MUMSH_MSAN)

sanitize-all: asan ubsan msan

lint:
	cpplint --linelength=120 --filter=-legal,-readability/casting,-whitespace,-runtime/printf,-runtime/threadsafe_fn,-readability/todo,-build/include_subdir,-build/header_guard include/*.h src/*.c

static:
	cppcheck --enable=all -Iinclude include/*.h src/*.c

tidy:
	clang-tidy include/*.h src/*.c -- -Iinclude

qa: lint static tidy