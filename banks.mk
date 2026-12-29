# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := rules acts view load ground0 ground1 ground2 ground3 panel tune
SP_BANK_rules := 16
SP_BANK_acts := 19
SP_BANK_view := 17
SP_BANK_load := 18
SP_BANK_ground0 := 100
SP_BANK_ground1 := 101
SP_BANK_ground2 := 102
SP_BANK_ground3 := 103
SP_BANK_panel := 22
SP_BANK_tune := 23
SP_PAGE_NAMES := boot disk
SP_PAGE_boot := 40
SP_PAGE_disk := 41

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_rules := 
SP_ASSETS_acts := 
SP_ASSETS_view := 
SP_ASSETS_load := 
SP_ASSETS_ground0 := data/ground0.bin
SP_ASSETS_ground1 := data/ground1.bin
SP_ASSETS_ground2 := data/ground2.bin
SP_ASSETS_ground3 := data/ground3.bin
SP_ASSETS_panel := 
SP_ASSETS_tune := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank rules: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_rules) -o$@

# Bank acts: 16K bank 19, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_acts)),$(TMP_DIR)/bank_acts.o)
$(TMP_DIR)/bank_acts.o: $(call sp_lst_files,src/acts/acts.lst) $(SP_ASSETS_acts) $(DEPS) | dirs
	$(SAY) "  CC    bank acts (src/acts/acts.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_19 --constsegBANK_19 \
		--datasegBANK_19 --bsssegBANK_19 \
		$(SP_SRCS_acts) -o$@

# Bank view: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_view) -o$@

# Bank load: 16K bank 18, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_load)),$(TMP_DIR)/bank_load.o)
$(TMP_DIR)/bank_load.o: $(call sp_lst_files,src/load/load.lst) $(SP_ASSETS_load) $(DEPS) | dirs
	$(SAY) "  CC    bank load (src/load/load.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18 --constsegBANK_18 \
		--datasegBANK_18 --bsssegBANK_18 \
		$(SP_SRCS_load) -o$@

# Bank ground0: 16K bank 100, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_ground0)),$(TMP_DIR)/bank_ground0.o)
$(TMP_DIR)/bank_ground0.o: $(call sp_lst_files,src/ground0/ground0.lst) $(SP_ASSETS_ground0) $(DEPS) | dirs
	$(SAY) "  CC    bank ground0 (src/ground0/ground0.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_100 --constsegBANK_100 \
		--datasegBANK_100 --bsssegBANK_100 \
		$(SP_SRCS_ground0) -o$@

# Bank ground1: 16K bank 101, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_ground1)),$(TMP_DIR)/bank_ground1.o)
$(TMP_DIR)/bank_ground1.o: $(call sp_lst_files,src/ground1/ground1.lst) $(SP_ASSETS_ground1) $(DEPS) | dirs
	$(SAY) "  CC    bank ground1 (src/ground1/ground1.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_101 --constsegBANK_101 \
		--datasegBANK_101 --bsssegBANK_101 \
		$(SP_SRCS_ground1) -o$@

# Bank ground2: 16K bank 102, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_ground2)),$(TMP_DIR)/bank_ground2.o)
$(TMP_DIR)/bank_ground2.o: $(call sp_lst_files,src/ground2/ground2.lst) $(SP_ASSETS_ground2) $(DEPS) | dirs
	$(SAY) "  CC    bank ground2 (src/ground2/ground2.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_102 --constsegBANK_102 \
		--datasegBANK_102 --bsssegBANK_102 \
		$(SP_SRCS_ground2) -o$@

# Bank ground3: 16K bank 103, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_ground3)),$(TMP_DIR)/bank_ground3.o)
$(TMP_DIR)/bank_ground3.o: $(call sp_lst_files,src/ground3/ground3.lst) $(SP_ASSETS_ground3) $(DEPS) | dirs
	$(SAY) "  CC    bank ground3 (src/ground3/ground3.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_103 --constsegBANK_103 \
		--datasegBANK_103 --bsssegBANK_103 \
		$(SP_SRCS_ground3) -o$@

# Bank panel: 16K bank 22, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_panel)),$(TMP_DIR)/bank_panel.o)
$(TMP_DIR)/bank_panel.o: $(call sp_lst_files,src/panel/panel.lst) $(SP_ASSETS_panel) $(DEPS) | dirs
	$(SAY) "  CC    bank panel (src/panel/panel.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22 --constsegBANK_22 \
		--datasegBANK_22 --bsssegBANK_22 \
		$(SP_SRCS_panel) -o$@

# Bank tune: 16K bank 23, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_tune)),$(TMP_DIR)/bank_tune.o)
$(TMP_DIR)/bank_tune.o: $(call sp_lst_files,src/tune/tune.lst) $(SP_ASSETS_tune) $(DEPS) | dirs
	$(SAY) "  CC    bank tune (src/tune/tune.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_23 --constsegBANK_23 \
		--datasegBANK_23 --bsssegBANK_23 \
		$(SP_SRCS_tune) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@
