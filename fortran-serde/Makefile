# @file Makefile
# @brief Top-level developer & CI automation targets for fortran-serde.

BUILD_DIR ?= build

.PHONY: all build regen-ffi fmt fmt-check dialect-check doc-check lint test coverage shields check-all clean

all: build

build:
	cmake -B $(BUILD_DIR) -DFORTRAN_SERDE_BUILD_TESTS=ON -DFORTRAN_SERDE_BUILD_EXAMPLES=ON
	cmake --build $(BUILD_DIR) -j

regen-ffi:
	bash scripts/generate_bindings.sh

fmt:
	clang-format -i include/*.h src/*.h src/*.c tests/c/*.c

fmt-check:
	clang-format --dry-run --Werror include/*.h src/*.h src/*.c tests/c/*.c

dialect-check:
	python3 scripts/check_fortran_era_compliance.py
	python3 scripts/check_no_panics.py
	python3 scripts/check_enum_returns_clang.py
	bash scripts/generate_bindings.sh --check

doc-check:
	mkdir -p $(BUILD_DIR)/doxygen
	doxygen Doxyfile
	python3 scripts/check_fortran_docs.py
	python3 scripts/generate_undercovered.py --doc

lint: fmt-check dialect-check
	cppcheck --error-exitcode=1 --enable=warning,performance,portability --std=c89 \
		--inline-suppr -Iinclude -Isrc src

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

coverage:
	bash scripts/run_coverage.sh

shields:
	python3 scripts/update_shields.py

check-all: doc-check lint test coverage

clean:
	rm -rf $(BUILD_DIR) build-cov build-asan
