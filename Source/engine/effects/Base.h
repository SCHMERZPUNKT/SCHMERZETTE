// engine::effects::Base: a processing element that is not a chain (a leaf DSP unit).
// getProcessType returns 1. Chains return 0, which tells list-building code to recurse into them.
#pragma once

#include "../BaseProcessing.h"

namespace engine::effects
{

class Base : public BaseProcessing
{
public:
    virtual int getProcessType() const { return 1; }
};

} // namespace engine::effects
