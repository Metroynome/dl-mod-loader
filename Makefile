# Public commands. Compiler/library rules live in Makefile.eeglobal.
SHELL := /bin/sh
.DEFAULT_GOAL := all
REGION ?= all
LIBRARY ?= none
REGIONS := $(if $(filter all,$(REGION)),ntscu pal ntscj ntsck,$(REGION))
export LC_ALL := C

.PHONY: patch-file
patch-file:
	# One retail image. NTSC-U supplies only the embedded fallback graphics library.
	$(MAKE) --no-print-directory -f Makefile.eeglobal REGION=ntscu STORAGE=host CARD_BOOT=1 WORK=build/card card-image

.PHONY: all modules module catalog release check-release new-module clean clean-release _region _assets
all modules module: catalog
	+@set -eu; for region in $(REGIONS); do $(MAKE) --no-print-directory _region REGION=$$region; done
	$(MAKE) --no-print-directory _assets

# Build distributable modules without building the loader or updating HostFS.
.PHONY: mod-pack
mod-pack: catalog build/mapscan/mapscan.irx build/online/online.irx
	mkdir -p build/mod-pack $(foreach region,$(REGIONS),build/$(region)/publish)
	cp build/mapscan/mapscan.irx build/mod-pack/
	: > build/mod-pack.list
	+@set -eu; while IFS='|' read -r folder name lib mode supported objects; do \
	  case "$$name" in hello|menu-example|*-test) continue;; esac; \
	  for region in $(REGIONS); do \
	    case " $$supported " in *" $$region "*) ;; *) continue;; esac; \
	    $(MAKE) --no-print-directory -f Makefile.eeglobal REGION="$$region" MODULE="$$folder" IMAGE="$$name" pack-image; \
	  done; \
	done < build/catalog.txt
	mkdir -p build/pack-utils
	cp build/online/online.irx $(addprefix $(PS2SDK)/iop/irx/,ps2dev9.irx netman.irx smap.irx ps2ip-nm.irx) $(PS2SDK)/LICENSE build/pack-utils/
	cd build/pack-utils && tar -cf ../mod-pack/online-utils.tar *.irx LICENSE

# Build metadata comes directly from each module's Makefile.defs.
catalog:
	@mkdir -p build
	+@set -eu; for defs in modules/*/Makefile.defs; do \
	  test -f "$$defs" || continue; \
	  $(MAKE) --no-print-directory -s -f Makefile.eeglobal MODULE=$${defs%/Makefile.defs} describe; \
	done > build/catalog.new
	@mv build/catalog.new build/catalog.txt

# Every module uses the same link base. The runtime chooses its actual address.
_region:
	+@set -eu; work=build/$(REGION); mkdir -p "$$work/publish"; \
	if test -z '$(NAME)'; then \
	  $(MAKE) --no-print-directory -f Makefile.eeglobal REGION=$(REGION) image; \
	  mkdir -p build/dist; cp "$$work/publish/loader.pnach" build/dist/mod-loader.$(REGION).pnach; \
	fi; \
	while IFS='|' read -r folder name lib mode supported objects; do \
	  test -n '$(NAME)' || test "$$folder" != 'modules/mod-loader-settings' || continue; \
	  test -z '$(NAME)' || test "$$folder" = 'modules/$(NAME)' || continue; \
	  case " $$supported " in *" $(REGION) "*) ;; *) continue;; esac; \
	  $(MAKE) --no-print-directory -f Makefile.eeglobal REGION=$(REGION) MODULE="$$folder" IMAGE="$$name" image; \
	  mkdir -p hostfs/dl/mods build/dist/hostfs/dl/mods; \
	  cp "$$work/publish/$$name.$(REGION).bin" hostfs/dl/mods/; \
	  cp "$$work/publish/$$name.$(REGION).bin" build/dist/hostfs/dl/mods/; \
	done < build/catalog.txt
_assets: build/mapscan/mapscan.irx build/online/online.irx
	@mkdir -p hostfs/dl/mods/utils build/dist/hostfs/dl/mods/utils build/dist/hostfs/dl/mods/debug build/dist/hostfs/dl/config
	cp $< hostfs/dl/mods/utils/
	cp $< build/dist/hostfs/dl/mods/utils/
	@mkdir -p hostfs/dl/mods/utils/online build/dist/hostfs/dl/mods/utils/online
	cp build/online/online.irx $(addprefix $(PS2SDK)/iop/irx/,ps2dev9.irx netman.irx smap.irx ps2ip-nm.irx) hostfs/dl/mods/utils/online/
	cp $(PS2SDK)/LICENSE hostfs/dl/mods/utils/online/PS2SDK-LICENSE.txt
	cp hostfs/dl/mods/utils/online/* build/dist/hostfs/dl/mods/utils/online/
	@set -eu; dest=build/dist/hostfs/dl; \
	for list in modules.txt config/modules.txt mods/debug/exceptionhandler.bin; do \
	  if test -f "hostfs/dl/$$list"; then cp "hostfs/dl/$$list" "$$dest/$$list"; else rm -f "$$dest/$$list"; fi; \
	done; \
	cp hostfs/dl/maploader-online.txt "$$dest/"; \
	for asset in hostfs/dl/*.version hostfs/dl/*.wad hostfs/dl/*.world hostfs/dl/*.sound hostfs/dl/*.map hostfs/dl/*.bg hostfs/dl/*.thumb hostfs/dl/*.code; do \
	  test ! -f "$$asset" || cp "$$asset" "$$dest/"; \
	done

.PHONY: storage-check
build/storage.txt: storage-check
	@mkdir -p build
	@echo "$(if $(filter usb,$(STORAGE)),usb,host)" > $@.new
	@cmp -s $@.new $@ || mv $@.new $@

build/mapscan/mapscan.irx: build/storage.txt $(wildcard iop/mapscan/*) include/mapscan.h include/dlstorage.h
	mkdir -p build/mapscan
	cp -R iop/mapscan/. build/mapscan/
	$(MAKE) -C build/mapscan -B

build/online/online.irx: $(wildcard modules/online/iop/*) modules/online/transport.h include/module.h include/types.h
	mkdir -p build/online
	cp -R modules/online/iop/. build/online/
	$(MAKE) -C build/online

release:
	$(MAKE) all REGION=all NAME=
	sh tools/release.sh
check-release:
	sh tools/release.sh check
clean-release:
	sh tools/release.sh clean
new-module:
	sh tools/new-module.sh "$(NAME)" "$(LIBRARY)"
clean:
	@case '$(NAME)' in *[!a-z0-9_-]*) echo 'Invalid module name' >&2; exit 1;; esac
ifeq ($(strip $(NAME)),)
	rm -rf build
	rm -f hostfs/dl/mods/*.ntscu.bin hostfs/dl/mods/*.pal.bin hostfs/dl/mods/*.ntscj.bin hostfs/dl/mods/*.ntsck.bin
else
	$(MAKE) --no-print-directory -f Makefile.eeglobal MODULE=modules/$(NAME) clean-module
endif
