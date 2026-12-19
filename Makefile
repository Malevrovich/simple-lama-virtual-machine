CC := clang-18
export CC

BUILD_DIR ?= build
PRESET ?= clang18
LAMA_RUNTIME_SOURCE_DIR ?= $(CURDIR)/Lama/runtime
LAMA_RUNTIME_ARCHIVE ?=

ifneq ($(words $(abspath $(BUILD_DIR))),1)
$(error BUILD_DIR must be a non-empty path without spaces)
endif

build := $(abspath $(BUILD_DIR))/$(PRESET)
vm := $(build)/simple-lama-virtual-machine

.PHONY: all configure simple-lama-virtual-machine lama lama-runtime tooling help
.PHONY: run run-bc test test-lama-regressions update-goldens

all: simple-lama-virtual-machine

help:
	@echo 'make                         Build the C++20 scaffold and Lama runtime'
	@echo 'make PRESET=clang18-release  Build with optimizations'
	@echo 'make test                    Compare VM output and exit codes with *.vm.t'
	@echo 'make update-goldens          Accept changes from the last project VM test run'
	@echo '                             Snapshots include errors, even from the interpreter stub.'
	@echo 'make lama                    Build and install Lama from the submodule'
	@echo 'make tooling                 Refresh clangd databases'
	@echo
	@echo 'make run FILE=Main.lama      Compile and run a Lama source file'
	@echo 'make run-bc FILE=Main.bc     Run a bytecode file'
	@echo 'make test-lama-regressions   Run the Lama and stdlib VM regression suites'

configure:
	cmake --preset "$(PRESET)" -B "$(build)" \
		-DLAMA_RUNTIME_SOURCE_DIR="$(LAMA_RUNTIME_SOURCE_DIR)" \
		-DLAMA_RUNTIME_ARCHIVE="$(LAMA_RUNTIME_ARCHIVE)" \
		-DBUILD_TESTING=ON

simple-lama-virtual-machine: configure
	cmake --build "$(build)"

lama-runtime: configure
	cmake --build "$(build)" --target lama-runtime-archive

lama:
	cd Lama && GNUMAKEFLAGS="CC=$(CC)" opam exec -- dune build --profile=release @install
	cd Lama && opam exec -- dune install --profile=release

# Bear records the upstream C sources for clangd. CMake exports the C++ database.
tooling:
	$(MAKE) configure BUILD_DIR=build PRESET=clang18
	mkdir -p build/lama
	bear --output build/lama/compile_commands.json -- $(MAKE) -B -C Lama/virtual_machine \
		"CC=$(CC)" BUILD_DIR="$(CURDIR)/build/lama/vm" TARGET="$(CURDIR)/build/lama/lamavm"

run: simple-lama-virtual-machine
	$(if $(filter %.lama,$(FILE)),,$(error usage: make run FILE=Main.lama))
	@cd "$$(dirname -- "$$FILE")" && lamac -b -I . "./$$(basename -- "$$FILE")"
	@"$(vm)" "$${FILE%.lama}.bc"

run-bc: simple-lama-virtual-machine
	$(if $(filter %.bc,$(FILE)),,$(error usage: make run-bc FILE=Main.bc))
	@"$(vm)" "$$FILE"

test: simple-lama-virtual-machine
	ctest --test-dir "$(build)" --output-on-failure --no-tests=error

update-goldens: configure $(filter test,$(MAKECMDGOALS))
	cmake --build "$(build)" --target update-goldens

# Lama/src/dune runs git from the build directory to generate version.ml.
test-lama-regressions: simple-lama-virtual-machine
	cd Lama && \
		GIT_DIR="$$(git rev-parse --absolute-git-dir)" \
		LAMA_VM="$(vm)" MAKEFILES="$(CURDIR)/tests/upstream_vm.mk" \
		GNUMAKEFLAGS="CC=$(CC)" opam exec -- \
		dune runtest --profile release --build-dir "$(build)/lama-regressions" \
			--disable-promotion --force regression/vm stdlib/regression/vm
