BUILD_DIR="./build"
TEST_DIR="./build/tests"
TARGETS=("engine" "engine_tests")

cmake --build "$BUILD_DIR" --target "${TARGETS[@]}" -j

if [ -n "$1" ]; then
    ctest --test-dir "$TEST_DIR" -R "$1" --output-on-failure
else
    ctest --test-dir "$TEST_DIR" --output-on-failure
fi