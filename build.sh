#!/usr/bin/env bash
set -euo pipefail

SRC_DIR="./src"
BUILD_DIR="./build"
EXTERNAL_DIR="./external"

HOST_EXEC="app"
LIB_NAME="libapp.so"

TRACY_PUBLIC="$EXTERNAL_DIR/tracy/public"
TRACY_LIB="$BUILD_DIR/libTracyClient.so"

SUBCMD="${1:-all}"
MODE="${2:-debug}"

COMMON_CXXFLAGS=(
  -std=c++20
  -I"$SRC_DIR"
  -isystem "$EXTERNAL_DIR"
  -isystem "$TRACY_PUBLIC"
)

COMMON_LDFLAGS=(
  -fuse-ld=lld
)

COMMON_LIBS=(
  -lvulkan
  -lglfw
  -ldl
)

WARNING_FLAGS=(
  -Wall
  -Wextra
  -Wpedantic
  -Wconversion
  -Wsign-conversion
  -Wshadow
  -Wno-missing-field-initializers
  -fdiagnostics-color=always
)

MODE_CXXFLAGS=()
MODE_LDFLAGS=()
MODE_LIBS=()

configure_mode() {
  MODE_CXXFLAGS=()
  MODE_LDFLAGS=()
  MODE_LIBS=()

  case "$MODE" in
    debug)
      MODE_CXXFLAGS+=(
        -g3
        -O0
        -Werror
        -DDEBUG
        -DVK_ENABLE_VALIDATION
        -DHOT_RELOAD
      )
      ;;

    debug-sanitize)
      MODE_CXXFLAGS+=(
        -g3
        -O1
        -Werror
        -DDEBUG
        -DVK_ENABLE_VALIDATION
        -DHOT_RELOAD
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -fno-sanitize-recover=all
      )
      ;;

    profile)
      MODE_CXXFLAGS+=(
        -g3
        -O2
        -march=native
        -DHOT_RELOAD
        -DTRACY_ENABLE
        -DTRACY_ON_DEMAND
        -pthread
      )

      MODE_LDFLAGS+=(
        -L"$BUILD_DIR"
        '-Wl,-rpath,$ORIGIN'
      )

      MODE_LIBS+=(
        -lTracyClient
      )
      ;;

    release)
      MODE_CXXFLAGS+=(
        -O2
        -DNDEBUG
      )
      ;;

    *)
      printf 'unknown mode: %s\n' "$MODE" >&2
      return 1
      ;;
  esac
}

build_tracy() {
  local t0=$SECONDS
  local tmp="$TRACY_LIB.tmp"

  rm -f "$tmp"

  g++ \
    -std=c++20 \
    -O2 \
    -g \
    -fPIC \
    -DTRACY_ENABLE \
    -DTRACY_ON_DEMAND \
    -I"$TRACY_PUBLIC" \
    "$TRACY_PUBLIC/TracyClient.cpp" \
    -shared \
    -Wl,-soname,libTracyClient.so \
    -pthread \
    -ldl \
    -o "$tmp"

  mv -f "$tmp" "$TRACY_LIB"

  printf '[tracy]   built libTracyClient.so (%ds)\n' "$((SECONDS - t0))"
}

ensure_tracy() {
  if [[ "$MODE" != "profile" ]]; then
    return
  fi

  if [[ -f "$TRACY_LIB" ]]; then
    return
  fi

  printf '[tracy]   libTracyClient.so missing, building it\n'
  build_tracy
}

build_host() {
  ensure_tracy

  local t0=$SECONDS

  g++ \
    "${COMMON_CXXFLAGS[@]}" \
    "${WARNING_FLAGS[@]}" \
    "${MODE_CXXFLAGS[@]}" \
    "$SRC_DIR/host/main.cpp" \
    "${COMMON_LDFLAGS[@]}" \
    "${MODE_LDFLAGS[@]}" \
    "${COMMON_LIBS[@]}" \
    "${MODE_LIBS[@]}" \
    -o "$BUILD_DIR/$HOST_EXEC"

  printf '[host]    built %s (%s, %ds)\n' \
    "$HOST_EXEC" \
    "$MODE" \
    "$((SECONDS - t0))"
}

build_lib() {
  ensure_tracy

  local t0=$SECONDS
  local output="$BUILD_DIR/$LIB_NAME"
  local tmp="$BUILD_DIR/$LIB_NAME.tmp"

  rm -f "$tmp"

  if ! g++ \
    "${COMMON_CXXFLAGS[@]}" \
    "${WARNING_FLAGS[@]}" \
    "${MODE_CXXFLAGS[@]}" \
    -fPIC \
    "$SRC_DIR/lib/main.cpp" \
    -shared \
    "${COMMON_LDFLAGS[@]}" \
    "${MODE_LDFLAGS[@]}" \
    "${COMMON_LIBS[@]}" \
    "${MODE_LIBS[@]}" \
    -o "$tmp"
  then
    rm -f "$tmp"
    return 1
  fi

  mv -f "$tmp" "$output"

  printf '[lib]     built %s (%s, %ds)\n' \
    "$LIB_NAME" \
    "$MODE" \
    "$((SECONDS - t0))"
}

build_shaders() {
  mkdir -p "$BUILD_DIR/shaders"

  local count=0
  local shader
  local out

  for shader in "$SRC_DIR"/shaders/*.slang; do
    [[ -e "$shader" ]] || continue

    out="$BUILD_DIR/shaders/$(basename "${shader%.slang}").spv"

    slangc \
      "$shader" \
      -matrix-layout-column-major \
      -target spirv \
      -profile spirv_1_4 \
      -emit-spirv-directly \
      -fvk-use-entrypoint-name \
      -entry vertexMain \
      -entry fragmentMain \
      -o "$out"

    count=$((count + 1))
  done

  printf '[shaders] compiled %d shader(s)\n' "$count"
}

run_host() {
  printf '[run]     %s (%s)\n' "$HOST_EXEC" "$MODE"
  "$BUILD_DIR/$HOST_EXEC"
}

print_usage() {
  cat <<EOF
Usage:
  $0 <command> [mode]

Commands:
  all       Build host, library, shaders, then run
  build     Build host and library
  host      Build host only
  lib       Build hot-reload library only
  shaders   Build shaders only
  tracy     Force rebuild Tracy client
  run       Run host

Modes:
  debug
  debug-sanitize
  profile
  release

Examples:
  $0
  $0 all debug
  $0 all profile
  $0 lib profile
  $0 tracy profile
EOF
}

mkdir -p "$BUILD_DIR"

configure_mode

case "$SUBCMD" in
  all)
      build_host
      build_lib
      build_shaders
      run_host
      ;;
  build) 
      build_host 
      build_lib 
      ;;
  host) build_host ;;
  lib) build_lib ;;
  shaders) build_shaders ;;
  tracy) build_tracy ;;
  run) run_host ;;
  *) print_usage >&2 exit 1 ;;
esac
