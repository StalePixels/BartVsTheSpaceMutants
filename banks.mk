# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := load rules view fig1a fig1b fig2a fig2b fig2c fig3a fig3b fig4a fig4b fig5a fig5b
SP_BANK_load := 22
SP_BANK_rules := 12
SP_BANK_view := 13
SP_BANK_fig1a := 31
SP_BANK_fig1b := 32
SP_BANK_fig2a := 33
SP_BANK_fig2b := 34
SP_BANK_fig2c := 35
SP_BANK_fig3a := 36
SP_BANK_fig3b := 37
SP_BANK_fig4a := 38
SP_BANK_fig4b := 39
SP_BANK_fig5a := 40
SP_BANK_fig5b := 41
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
SP_ASSETS_load := 
SP_ASSETS_rules := 
SP_ASSETS_view := 
SP_ASSETS_fig1a := data/figures1a.bin
SP_ASSETS_fig1b := data/figures1b.bin
SP_ASSETS_fig2a := data/figures2a.bin
SP_ASSETS_fig2b := data/figures2b.bin
SP_ASSETS_fig2c := data/figures2c.bin
SP_ASSETS_fig3a := data/figures3a.bin
SP_ASSETS_fig3b := data/figures3b.bin
SP_ASSETS_fig4a := data/figures4a.bin
SP_ASSETS_fig4b := data/figures4b.bin
SP_ASSETS_fig5a := data/figures5a.bin
SP_ASSETS_fig5b := data/figures5b.bin
SP_ASSETS_boot := 
SP_ASSETS_disk := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank load: 16K bank 22, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_load)),$(TMP_DIR)/bank_load.o)
$(TMP_DIR)/bank_load.o: $(call sp_lst_files,src/load/load.lst) $(SP_ASSETS_load) $(DEPS) | dirs
	$(SAY) "  CC    bank load (src/load/load.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22 --constsegBANK_22 \
		--datasegBANK_22 --bsssegBANK_22 \
		$(SP_SRCS_load) -o$@

# Bank rules: 16K bank 12, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_12 --constsegBANK_12 \
		--datasegBANK_12 --bsssegBANK_12 \
		$(SP_SRCS_rules) -o$@

# Bank view: 16K bank 13, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/bank_view.o)
$(TMP_DIR)/bank_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    bank view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_13 --constsegBANK_13 \
		--datasegBANK_13 --bsssegBANK_13 \
		$(SP_SRCS_view) -o$@

# Bank fig1a: 16K bank 31, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig1a)),$(TMP_DIR)/bank_fig1a.o)
$(TMP_DIR)/bank_fig1a.o: $(call sp_lst_files,src/fig1a/fig1a.lst) $(SP_ASSETS_fig1a) $(DEPS) | dirs
	$(SAY) "  CC    bank fig1a (src/fig1a/fig1a.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_31 --constsegBANK_31 \
		--datasegBANK_31 --bsssegBANK_31 \
		$(SP_SRCS_fig1a) -o$@

# Bank fig1b: 16K bank 32, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig1b)),$(TMP_DIR)/bank_fig1b.o)
$(TMP_DIR)/bank_fig1b.o: $(call sp_lst_files,src/fig1b/fig1b.lst) $(SP_ASSETS_fig1b) $(DEPS) | dirs
	$(SAY) "  CC    bank fig1b (src/fig1b/fig1b.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_32 --constsegBANK_32 \
		--datasegBANK_32 --bsssegBANK_32 \
		$(SP_SRCS_fig1b) -o$@

# Bank fig2a: 16K bank 33, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig2a)),$(TMP_DIR)/bank_fig2a.o)
$(TMP_DIR)/bank_fig2a.o: $(call sp_lst_files,src/fig2a/fig2a.lst) $(SP_ASSETS_fig2a) $(DEPS) | dirs
	$(SAY) "  CC    bank fig2a (src/fig2a/fig2a.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_33 --constsegBANK_33 \
		--datasegBANK_33 --bsssegBANK_33 \
		$(SP_SRCS_fig2a) -o$@

# Bank fig2b: 16K bank 34, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig2b)),$(TMP_DIR)/bank_fig2b.o)
$(TMP_DIR)/bank_fig2b.o: $(call sp_lst_files,src/fig2b/fig2b.lst) $(SP_ASSETS_fig2b) $(DEPS) | dirs
	$(SAY) "  CC    bank fig2b (src/fig2b/fig2b.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_34 --constsegBANK_34 \
		--datasegBANK_34 --bsssegBANK_34 \
		$(SP_SRCS_fig2b) -o$@

# Bank fig2c: 16K bank 35, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig2c)),$(TMP_DIR)/bank_fig2c.o)
$(TMP_DIR)/bank_fig2c.o: $(call sp_lst_files,src/fig2c/fig2c.lst) $(SP_ASSETS_fig2c) $(DEPS) | dirs
	$(SAY) "  CC    bank fig2c (src/fig2c/fig2c.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_35 --constsegBANK_35 \
		--datasegBANK_35 --bsssegBANK_35 \
		$(SP_SRCS_fig2c) -o$@

# Bank fig3a: 16K bank 36, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig3a)),$(TMP_DIR)/bank_fig3a.o)
$(TMP_DIR)/bank_fig3a.o: $(call sp_lst_files,src/fig3a/fig3a.lst) $(SP_ASSETS_fig3a) $(DEPS) | dirs
	$(SAY) "  CC    bank fig3a (src/fig3a/fig3a.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_36 --constsegBANK_36 \
		--datasegBANK_36 --bsssegBANK_36 \
		$(SP_SRCS_fig3a) -o$@

# Bank fig3b: 16K bank 37, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig3b)),$(TMP_DIR)/bank_fig3b.o)
$(TMP_DIR)/bank_fig3b.o: $(call sp_lst_files,src/fig3b/fig3b.lst) $(SP_ASSETS_fig3b) $(DEPS) | dirs
	$(SAY) "  CC    bank fig3b (src/fig3b/fig3b.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_37 --constsegBANK_37 \
		--datasegBANK_37 --bsssegBANK_37 \
		$(SP_SRCS_fig3b) -o$@

# Bank fig4a: 16K bank 38, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig4a)),$(TMP_DIR)/bank_fig4a.o)
$(TMP_DIR)/bank_fig4a.o: $(call sp_lst_files,src/fig4a/fig4a.lst) $(SP_ASSETS_fig4a) $(DEPS) | dirs
	$(SAY) "  CC    bank fig4a (src/fig4a/fig4a.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_38 --constsegBANK_38 \
		--datasegBANK_38 --bsssegBANK_38 \
		$(SP_SRCS_fig4a) -o$@

# Bank fig4b: 16K bank 39, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig4b)),$(TMP_DIR)/bank_fig4b.o)
$(TMP_DIR)/bank_fig4b.o: $(call sp_lst_files,src/fig4b/fig4b.lst) $(SP_ASSETS_fig4b) $(DEPS) | dirs
	$(SAY) "  CC    bank fig4b (src/fig4b/fig4b.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_39 --constsegBANK_39 \
		--datasegBANK_39 --bsssegBANK_39 \
		$(SP_SRCS_fig4b) -o$@

# Bank fig5a: 16K bank 40, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig5a)),$(TMP_DIR)/bank_fig5a.o)
$(TMP_DIR)/bank_fig5a.o: $(call sp_lst_files,src/fig5a/fig5a.lst) $(SP_ASSETS_fig5a) $(DEPS) | dirs
	$(SAY) "  CC    bank fig5a (src/fig5a/fig5a.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_40 --constsegBANK_40 \
		--datasegBANK_40 --bsssegBANK_40 \
		$(SP_SRCS_fig5a) -o$@

# Bank fig5b: 16K bank 41, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_fig5b)),$(TMP_DIR)/bank_fig5b.o)
$(TMP_DIR)/bank_fig5b.o: $(call sp_lst_files,src/fig5b/fig5b.lst) $(SP_ASSETS_fig5b) $(DEPS) | dirs
	$(SAY) "  CC    bank fig5b (src/fig5b/fig5b.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_41 --constsegBANK_41 \
		--datasegBANK_41 --bsssegBANK_41 \
		$(SP_SRCS_fig5b) -o$@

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
