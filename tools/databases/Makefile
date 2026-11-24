# Generates doc/missing_data.md, the report of the data missing from the HKF
# databases (database/hkf.dat and database/thermoddem.dat), compared with
# phreeqc.dat's species and phases.
#
#   make          generate the report

ROOT   = ../..
REPORT = $(ROOT)/doc/missing_data.md

.PHONY: all
all: $(REPORT)

# thermoddem.dat is not in git: converted from assets/ when missing.
$(ROOT)/database/thermoddem.dat:
	$(MAKE) -C ../thermoddem ../../database/thermoddem.dat

$(REPORT): missing_data.py ../supcrt92/sprons92.py $(ROOT)/database/hkf.dat \
		$(ROOT)/database/thermoddem.dat $(ROOT)/phreeqc3/database/phreeqc.dat
	python3 -I -B missing_data.py $(ROOT) $@
