# Generates database/thermoddem.dat, the PHREEQC database converted from
# Thermoddem, and doc/thermoddem_fixme.md, the report of missing and
# inconsistent entries of the Thermoddem database.
#
#   make          convert the database, build hkf25 and generate the report
#
# hkf25 is built by CMake, in the build directory BUILD (by default the
# development build, see doc/documentation.md), which must be configured:
#   make BUILD=<build directory>

ROOT     = ../..
BUILD    = $(ROOT)/build/current/build
HKF25    = $(BUILD)/tools/thermoddem/hkf25
XML      = $(ROOT)/assets/xml_thermoddem_lvl2_no-org_10jul26.xml
REPORT   = $(ROOT)/doc/thermoddem_fixme.md
DATABASE = $(ROOT)/database/thermoddem.dat

.PHONY: all
all: $(DATABASE) $(REPORT)

$(DATABASE): thermoddem_to_dat.py thermoddem.py ../databases/gas_binary_parameters.py $(XML)
	mkdir -p $(dir $@)
	python3 -I -B thermoddem_to_dat.py $(XML) $@

$(HKF25): hkf25.cpp CMakeLists.txt
	cmake --build $(BUILD) --target hkf25

$(REPORT): report.py thermoddem.py $(HKF25) $(XML)
	python3 -I -B report.py $(XML) $(HKF25) $@
