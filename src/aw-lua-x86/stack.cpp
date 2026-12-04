#include "stack.hpp"
#include "cls_eulerangles.hpp"
#include "cls_guiobject.hpp"
#include "cls_vector3.hpp"

namespace aw::lua {
template<> struct StackClass<EulerAngles> { using type = ClsEulerAngles; };
template<> struct StackClass<GuiObjectHandle> { using type = ClsGuiObject; };
template<> struct StackClass<Vector3> { using type = ClsVector3; };

template void State::Push<EulerAngles>(EulerAngles*);
template void State::Push<GuiObjectHandle>(GuiObjectHandle*);
template void State::Push<Vector3>(Vector3*);
template Vector3* State::GetPtr<Vector3>(int);
} // namespace aw::lua
