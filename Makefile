CC ?= cc
CLANG ?= clang
PYTHON ?= python3
CFLAGS ?= -std=gnu17 -O2 
CFLAGS += -Wall -Wextra -Werror -pedantic -Wno-unused-result -Wconversion -Wvla
MUMSH_SRC = $(wildcard src/*.c)
MUMSH = mumsh
MUMSH_ASAN = mumsh_asan
MUMSH_ASAN_FLAGS = -DDEBUG -g -fsanitize=address -fno-omit-frame-pointer -fno-sanitize-recover=all
MUMSH_UBSAN = mumsh_ubsan
MUMSH_UBSAN_FLAGS = -DDEBUG -g -fsanitize=undefined,integer,bounds,float-divide-by-zero,implicit-conversion,float-cast-overflow,nullability -fno-omit-frame-pointer -fno-sanitize-recover=all
MUMSH_MSAN = mumsh_msan
MUMSH_MSAN_FLAGS = -DDEBUG -g -fsanitize=memory -fno-omit-frame-pointer -fsanitize-memory-track-origins -fPIE -pie
.PHONY: all clean run test asan ubsan msan sanitize-all lint static qa

all: $(MUMSH)
	@echo mumsh successfully constructed

$(MUMSH): $(MUMSH_SRC)
	$(CC) $(CFLAGS) -o $(MUMSH) $(MUMSH_SRC)

$(MUMSH_ASAN) : $(MUMSH_SRC)
	$(CLANG) $(CFLAGS) $(MUMSH_ASAN_FLAGS) -o $(MUMSH_ASAN) $(MUMSH_SRC)

$(MUMSH_UBSAN) : $(MUMSH_SRC)
	$(CLANG) $(CFLAGS) $(MUMSH_UBSAN_FLAGS) -o $(MUMSH_UBSAN) $(MUMSH_SRC)

$(MUMSH_MSAN) : $(MUMSH_SRC)
	$(CLANG) $(CFLAGS) $(MUMSH_MSAN_FLAGS) -o $(MUMSH_MSAN) $(MUMSH_SRC)

.c.o:
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(RM) *.o *.a *~ $(MUMSH) $(MUMSH_ASAN) $(MUMSH_UBSAN) $(MUMSH_MSAN)
	$(RM) -r tests/__pycache__

run: $(MUMSH)
	./$(MUMSH)

test: $(MUMSH)
	$(PYTHON) -m unittest -v tests/test_shell.py

asan: $(MUMSH_ASAN)
	@echo Built $(MUMSH_ASAN)

ubsan: $(MUMSH_UBSAN)
	@echo Built $(MUMSH_UBSAN)

msan: $(MUMSH_MSAN)
	@echo Built $(MUMSH_MSAN)

sanitize-all: asan ubsan msan

lint:
	cpplint --linelength=120 --filter=-legal,-readability/casting,-whitespace,-runtime/printf,-runtime/threadsafe_fn,-readability/todo include/*.h src/*.c

static:
	cppcheck --enable=all include/*.h src/*.c

tidy:
	clang-tidy include/*.h src/*.c --

qa: lint static tidy
