# Makefile
# Build rules for EECS 370 P4

# BE SURE to copy your assembler.c to the same directory as your simulator.c!

CXX = gcc

CXXFLAGS = -std=c99 -Wall -Werror -g3
LINKFLAGS = -lm

# Compile Simulator with Cache
simulator: cache.c simulator.c
	$(CXX) $(CXXFLAGS) $^ $(LINKFLAGS) -o $@

# Compile Assembler
assembler: assembler.c
	$(CXX) $(CXXFLAGS) $< -o $@

# Compile Linker
linker: linker.c
	$(CXX) $(CXXFLAGS) $< -o $@

# Compile any C program
%.exe: %.c
	$(CXX) $(CXXFLAGS) $< $(LINKFLAGS) -o $@

# Assemble an LC2K file into Machine Code
%.mc: %.as assembler
	./assembler $< $@

%.mc: %.s assembler
	./assembler $< $@

%.mc: %.lc2k assembler
	./assembler $< $@

# Simulate a Machine Code program to a file
%.out: %.mc simulator
	./simulator $< $(wordlist 2, 4, $(subst ., ,$*)) > $@

# Compare output to a *.mc.correct or *.out.correct file
%.diff: % %.correct
	diff $^ > $@

%.sdiff: % %.correct
	sdiff $^ > $@

# Remove anything created by a makefile
clean:
	rm -f *.obj *.mc *.out *.exe *.diff *.sdiff assembler linker simulator simulator.o my_p1s_sim.o