# Generates database/thermoddem.dat, the PHREEQC database converted from
# Thermoddem, and doc/thermoddem_fixme.md, the report of missing and
# inconsistent entries of the Thermoddem database.
#
#   make          convert the database, build hkf25 and generate the report
#   make clean    remove hkf25

ROOT     = ../..
EXTERNAL = $(ROOT)/external/calculisto
XML      = $(ROOT)/assets/xml_thermoddem_lvl2_no-org_10jul26.xml
REPORT   = $(ROOT)/doc/thermoddem_fixme.md
DATABASE = $(ROOT)/database/thermoddem.dat

CXXFLAGS = -std=c++26 -O2 \
	-I$(EXTERNAL)/hkf/include \
	-I$(EXTERNAL)/iapws/include \
	-I$(EXTERNAL)/root_finding/include \
	-I$(EXTERNAL)/auto_diff/include \
	-I$(EXTERNAL)/array/include \
	-I$(EXTERNAL)/finite_difference/include
LDLIBS   = -lfmt

.PHONY: all clean
all: $(DATABASE) $(REPORT)

$(DATABASE): thermoddem_to_dat.py thermoddem.py ../databases/gas_binary_parameters.py $(XML)
	mkdir -p $(dir $@)
	python3 -I -B thermoddem_to_dat.py $(XML) $@

hkf25: hkf25.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

$(REPORT): report.py thermoddem.py hkf25 $(XML)
	python3 -I -B report.py $(XML) ./hkf25 $@

clean:
	rm -f hkf25
