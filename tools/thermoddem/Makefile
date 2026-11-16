# Generates doc/thermoddem_fixme.md, the report of missing and inconsistent
# entries of the Thermoddem database.
#
#   make          build hkf25 and generate the report
#   make clean    remove hkf25

ROOT     = ../..
EXTERNAL = $(ROOT)/external/calculisto
XML      = $(ROOT)/assets/xml_thermoddem_lvl2_no-org_10jul26.xml
REPORT   = $(ROOT)/doc/thermoddem_fixme.md

CXXFLAGS = -std=c++26 -O2 \
	-I$(EXTERNAL)/hkf/include \
	-I$(EXTERNAL)/iapws/include \
	-I$(EXTERNAL)/root_finding/include \
	-I$(EXTERNAL)/auto_diff/include \
	-I$(EXTERNAL)/array/include \
	-I$(EXTERNAL)/finite_difference/include
LDLIBS   = -lfmt

.PHONY: all clean
all: $(REPORT)

hkf25: hkf25.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

$(REPORT): report.py thermoddem.py hkf25 $(XML)
	python3 -I -B report.py $(XML) ./hkf25 $@

clean:
	rm -f hkf25
