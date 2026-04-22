CC := $(ANDROID_HOME)/ndk/29.0.14206865/toolchains/llvm/prebuilt/linux-x86_64/bin/clang
STRIP := $(ANDROID_HOME)/ndk/29.0.14206865/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip

CFLAGS := -fno-unwind-tables -fno-asynchronous-unwind-tables -Wl,--gc-sections  \
		  -Wl,--icf=all -Wl,-z,norelro -Wl,--pack-dyn-relocs=relr -nostartfiles \
		  -Wl,--strip-all -Wl,--exclude-libs,ALL -Wl,-z,lazy -fno-plt           \
		  -fvisibility=hidden -Wl,--build-id=none -Wl,--as-needed -Oz           \
		  -Wall -Wextra -Wpedantic -Wno-gnu-flexible-array-initializer

all:
	mkdir -p build
	mkdir -p build/arm64-v8a
	mkdir -p build/armeabi-v7a
	mkdir -p build/x86
	mkdir -p build/x86_64

	$(CC) --target=aarch64-linux-android34 -shared -fPIC -o build/arm64-v8a/libexample.so main.c -llog $(CFLAGS)
	$(CC) --target=armv7a-linux-androideabi34 -shared -fPIC -o build/armeabi-v7a/libexample.so main.c -llog $(CFLAGS)
	$(CC) --target=i686-linux-android34 -shared -fPIC -o build/x86/libexample.so main.c -llog -nostartfiles $(CFLAGS)
	$(CC) --target=x86_64-linux-android34 -shared -fPIC -o build/x86_64/libexample.so main.c -llog -nostartfiles $(CFLAGS)

	$(STRIP) --strip-all build/arm64-v8a/libexample.so
	$(STRIP) --strip-all build/armeabi-v7a/libexample.so
	$(STRIP) --strip-all build/x86/libexample.so
	$(STRIP) --strip-all build/x86_64/libexample.so

