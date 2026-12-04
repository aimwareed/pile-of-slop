#pragma once

namespace aw {
unsigned int RetAddrFindGadget(unsigned int base, unsigned int size);
unsigned int RetAddrFindGadget(unsigned int address, bool useFallback);
unsigned int RetAddrFindGadgetModule(unsigned int moduleHash);
}
