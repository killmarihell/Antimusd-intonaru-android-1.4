# Testes no PC (o APK e gerado pelo GitHub Actions; ver HANDOFF.md)
CORE := $(wildcard core/*.c) $(wildcard core/shine/*.c)
CF   := -O1 -g -std=gnu11 -Wall -Icore -Icore/shine -fsigned-char -fsanitize=address,undefined

.PHONY: host clean
host: build
	@for t in host/test_*.c; do n=$$(basename $$t .c); echo "== $$n"; \
	  gcc $(CF) $$t $(CORE) -lm -lpthread -o build/$$n && ./build/$$n build || exit 1; done
	@echo "== skin original identica a 1.0 (hash dos quadros)"; cd build && md5sum -c --quiet ../host/golden_skin0.md5 && echo "SKIN 0 IDENTICA"
build:
	mkdir -p build
clean:
	rm -rf build
