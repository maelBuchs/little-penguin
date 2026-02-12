savedcmd_myfd.mod := printf '%s\n'   myfd.o | awk '!x[$$0]++ { print("./"$$0) }' > myfd.mod
