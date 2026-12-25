TITLE      := Simulasi Supir Angkot
VERSION    := 1.00
TITLE_ID   := ANGK00001
CONTENT_ID := IV0000-ANGK00001_00-SIMULASIANGKOT00

T      := $(OO_PS4_TOOLCHAIN)
BIN    := $(T)/bin/linux
PKG    := $(BIN)/PkgTool.Core
CXX    := clang++
LD     := ld.lld
FLAGS  := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -O2 -isysroot $(T) -isystem $(T)/include/c++/v1 -isystem $(T)/include -I$(T)/samples/_common
LDFLAGS := -m elf_x86_64 -pie --script $(T)/link.x --eh-frame-hdr -L$(T)/lib -lc -lkernel -lc++ -lSceVideoOut -lSceSysmodule -lSceUserService -lScePad $(T)/lib/crt1.o
MODULES := sce_module/libc.prx sce_module/libSceFios2.prx

all: $(CONTENT_ID).pkg

build:
	mkdir -p build
build/main.o: src/main.cpp src/render.h src/aset.h src/jakarta.h src/orang.h src/ramai.h src/kendaraan.h | build
	$(CXX) $(FLAGS) -o $@ $<
build/graphics.o: $(T)/samples/_common/graphics.cpp | build
	$(CXX) $(FLAGS) -o $@ $<
eboot.bin: build/main.o build/graphics.o
	$(LD) $^ -o build/game.elf $(LDFLAGS)
	$(BIN)/create-fself -in=build/game.elf -out=build/game.oelf --eboot eboot.bin --paid 0x3800000000000011

sce_module/%.prx: $(T)/src/modules/%.prx
	mkdir -p sce_module && cp $< $@
sce_sys/about/right.sprx: $(T)/src/modules/right.sprx
	mkdir -p sce_sys/about && cp $< $@

sce_sys/param.sfo: Makefile
	$(PKG) sfo_new $@
	$(PKG) sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKG) sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKG) sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKG) sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKG) sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKG) sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKG) sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKG) sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKG) sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKG) sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png $(MODULES)
	$(BIN)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(CONTENT_ID).pkg: pkg.gp4
	$(PKG) pkg_build $< .

clean:
	rm -rf build eboot.bin pkg.gp4 *.pkg sce_sys/param.sfo sce_sys/about sce_module
