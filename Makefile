.PHONY: build debug run update

build:
	@cmake -S . -B build
	@make -C build

debug:
	@cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
	@make -C build

run:
	@./build/pg4g

update:
	@git submodule update --init --recursive
