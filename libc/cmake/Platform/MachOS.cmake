# MachOS uses the usual Unix ELF object/archive conventions. This does not
# enable Linux APIs: target compilation defines __machos__ and undefines Linux.
include(Platform/Linux)
