PS5_PAYLOAD_SDK ?= $(HOME)/ps5-payload-sdk
export PS5_PAYLOAD_SDK

VERSION    := $(shell sed -n 's/.*MAREA_VERSION "\(.*\)"/\1/p' include/marea.h)
TARGETS    := elfldr pldmgr queue wkautoload
BUILD      := build
DIST       := dist

.PHONY: all clean release test payloads

all: $(TARGETS) web

$(TARGETS):
	@mkdir -p $(BUILD)
	$(MAKE) -f tools/elf.mk TARGET=$@

wkautoload:
	@mkdir -p $(BUILD)
	$(MAKE) -f tools/app.mk TARGET=$@

web:
	@mkdir -p $(BUILD)/web
	cp -r src/web/* $(BUILD)/web/
	node tools/minify.js $(BUILD)/web/app.js > $(BUILD)/web/app.min.js
	node tools/minify.js $(BUILD)/web/app.css > $(BUILD)/web/app.min.css

payloads:
	./tools/sync_payloads.sh

test:
	./tools/verify.sh

release: all
	@mkdir -p $(DIST)/marea-$(VERSION)
	cp $(BUILD)/elfldr.elf $(DIST)/marea-$(VERSION)/
	cp $(BUILD)/pldmgr.elf $(DIST)/marea-$(VERSION)/
	cp $(BUILD)/queue.elf $(DIST)/marea-$(VERSION)/
	cp $(BUILD)/webkit-autoloader.elf $(DIST)/marea-$(VERSION)/
	cp -r frontend/chain $(DIST)/marea-$(VERSION)/chain/
	cp -r payloads $(DIST)/marea-$(VERSION)/payloads/
	cp docs/INSTALL.md $(DIST)/marea-$(VERSION)/INSTALL.md
	cd $(DIST) && zip -qr marea-$(VERSION).zip marea-$(VERSION)
	sha256sum $(DIST)/marea-$(VERSION).zip > $(DIST)/marea-$(VERSION).zip.sha256

clean:
	rm -rf $(BUILD) $(DIST)
