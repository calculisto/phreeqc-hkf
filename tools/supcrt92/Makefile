# Generates database/hkf.dat, the PHREEQC database with SUPCRT92's data, from
# sprons92.dat and Thermoddem's XML (for its names, master species and gram
# formula weights).
#
#   make          generate the database

ROOT     = ../..
SPRONS   = $(ROOT)/assets/sprons92.dat
XML      = $(ROOT)/assets/xml_thermoddem_lvl2_no-org_10jul26.xml
DATABASE = $(ROOT)/database/hkf.dat

.PHONY: all
all: $(DATABASE)

$(DATABASE): supcrt92_to_dat.py sprons92.py ../thermoddem/thermoddem.py ../databases/gas_binary_parameters.py $(SPRONS) $(XML)
	mkdir -p $(dir $@)
	python3 -I -B supcrt92_to_dat.py $(SPRONS) $(XML) $@
