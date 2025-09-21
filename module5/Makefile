# Define variable CC to be the compiler we want to use
CC = clang

# Define CFLAGS for the flags we will want to use with clang
CFLAGS = -g -Wall

TARGETS = clean redirections 

# If no arguments are passed to make, it will attempt the 'redirections' target
default: redirections

# This runs the 'clean' and 'redirections.c' targets when 'make all' is run
all: $(TARGETS)

# This will construct the binary 'redirections'
# $^ = names of all the dependent files, deduped and with spaces
# $@ = complete name of the target
redirections: redirections.c
	$(CC) $(CFLAGS) $< -o $@

# $(RM) is the platform agnostic way to delete a file (here rm -f)
clean:
	$(RM) -rf redirections *~ *dSYM
