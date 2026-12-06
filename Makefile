NAME = BeManFM
TYPE = APP
APP_MIME_SIG = application/x-vnd.BeManFM
RDEFS = BeManFM.rdef
SRCS = main.cpp App.cpp MainWindow.cpp FilePane.cpp
LIBS = be tracker columnlistview translation localestub $(STDCPPLIBS)
SYSTEM_INCLUDE_PATHS = /boot/system/develop/headers/private/storage /boot/system/develop/headers/private/interface \
                       /boot/system/develop/headers/private/shared \
                       /boot/system/develop/headers/private/tracker
OPTIMIZE = FULL
WARNINGS = ALL

include $(BUILDHOME)/etc/makefile-engine

package: default
	@REV=$$(cat .pkg_rev 2>/dev/null || echo 1); REV=$$((REV + 1)); echo $$REV > .pkg_rev; \
	mkdir -p pkg_build/apps pkg_build/data/deskbar/menu/Applications; \
	cp -f objects.*/BeManFM pkg_build/apps/BeManFM; \
	mimeset -f pkg_build/apps/BeManFM; \
	ln -sf ../../../../apps/BeManFM pkg_build/data/deskbar/menu/Applications/BeManFM; \
	echo "name BeManFM" > pkg_build/.PackageInfo; \
	echo "version 1.3.1-$$REV" >> pkg_build/.PackageInfo; \
	echo "architecture x86_64" >> pkg_build/.PackageInfo; \
	echo 'summary "Natywny dwupanelowy menedżer plików dla Haiku"' >> pkg_build/.PackageInfo; \
	echo 'description "BeManFM to lekki, dwupanelowy menedżer plików inspirowany PCManFM i Thunarem, stworzony natywnie dla Haiku."' >> pkg_build/.PackageInfo; \
	echo 'packager "BeManFM Project <bemanfm@haiku-os.org>"' >> pkg_build/.PackageInfo; \
	echo 'vendor "BeManFM Project"' >> pkg_build/.PackageInfo; \
	echo 'licenses { "MIT" }' >> pkg_build/.PackageInfo; \
	echo 'copyrights { "2026 BeManFM Project" }' >> pkg_build/.PackageInfo; \
	echo "provides { BeManFM = 1.3.1-$$REV }" >> pkg_build/.PackageInfo; \
	echo "requires { haiku }" >> pkg_build/.PackageInfo; \
	package create -C pkg_build "BeManFM-1.3.1-$$REV-x86_64.hpkg"; \
	rm -rf pkg_build; \
	echo "Zbudowano pakiet: BeManFM-1.3.1-$$REV-x86_64.hpkg"
