##
## Web demo: builds the i386 guest (Linux, busybox, the tool and the samples)
## and v86 with the trap flag patch, in Docker, then the site.
##

BUILDER		=	ftrace-guest-builder
V86_BUILDER	=	ftrace-v86-builder
OUT			=	$(CURDIR)/public/guest

all: build

guest:
	docker build -q -t $(BUILDER) -f guest/builder.Dockerfile guest > /dev/null
	mkdir -p $(OUT)
	docker run --rm -v "$(CURDIR)/guest":/guest:ro -v "$(CURDIR)/..":/tool:ro \
		-v "$(OUT)":/out $(BUILDER) sh /guest/build.sh

v86:
	docker build -q -t $(V86_BUILDER) -f guest/v86.Dockerfile guest > /dev/null
	mkdir -p $(OUT)
	docker run --rm -v "$(CURDIR)/guest":/guest:ro -v "$(OUT)":/out \
		$(V86_BUILDER) sh /guest/build-v86.sh

node_modules: package.json
	npm install
	touch node_modules

build: guest v86 node_modules
	npm run build

test: node_modules
	npm run typecheck
	npm test
	npx playwright install --with-deps chromium
	npm run build
	npm run test:e2e

.PHONY: all guest v86 build test
