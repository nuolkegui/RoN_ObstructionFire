// RoN Obstruction Fire (v1.2)
// 贴墙（枪口被顶起/压下）时允许开火，保持顶枪姿势。
// 手动低姿/高姿、强制低姿：不处理，由游戏自己走近战/枪托（原版行为）。
//
// 性能：缓存前用 FName 比较（无字符串分配），首次命中后缓存 UFunction 指针，
// 之后每次 ProcessEvent 只做一次指针比较。

#include <Mod/CppUserModBase.hpp>
#include <Unreal/Hooks/Hooks.hpp>
#include <Unreal/UFunction.hpp>
#include <Unreal/UObject.hpp>
#include <Helpers/String.hpp>

#include <string>

static RC::Unreal::UObject* read_obj_prop(RC::Unreal::UObject* obj, const TCHAR* name)
{
    if (obj == nullptr)
    {
        return nullptr;
    }
    auto* ptr = obj->GetValuePtrByPropertyNameInChain(name);
    if (ptr == nullptr)
    {
        return nullptr;
    }
    return *static_cast<RC::Unreal::UObject**>(ptr);
}

static bool* bool_prop_ptr(RC::Unreal::UObject* obj, const TCHAR* name)
{
    if (obj == nullptr)
    {
        return nullptr;
    }
    return static_cast<bool*>(obj->GetValuePtrByPropertyNameInChain(name));
}

static bool read_bool(RC::Unreal::UObject* obj, const TCHAR* name)
{
    auto* p = bool_prop_ptr(obj, name);
    return p != nullptr && *p;
}

static RC::Unreal::FName g_event_fname{};
static RC::Unreal::UFunction* g_fire_input = nullptr;
static bool g_pending_restore = false;
static RC::Unreal::UObject* g_pending_pawn = nullptr;
static bool g_saved_up = false;
static bool g_saved_down = false;

static bool match_fire_input(RC::Unreal::UObject* Context, RC::Unreal::UFunction* Function)
{
    if (Function == nullptr)
    {
        return false;
    }
    if (g_fire_input != nullptr)
    {
        return Function == g_fire_input;
    }
    if (!(Function->GetFName() == g_event_fname))
    {
        return false;
    }
    if (Context == nullptr)
    {
        return false;
    }
    auto* cls = Context->GetClassPrivate();
    if (cls == nullptr)
    {
        return false;
    }
    const std::wstring cls_name = cls->GetName();
    if (cls_name.find(L"BP_BaseController") == std::wstring::npos)
    {
        return false;
    }
    g_fire_input = Function;
    return true;
}

class ObstructionFireMod : public RC::CppUserModBase
{
  public:
    ObstructionFireMod()
    {
        ModName = STR("RoN_ObstructionFire");
        ModVersion = STR("1.2");
        ModDescription = STR("Allow firing while the weapon is obstructed; manual ready left unchanged");
        ModAuthors = STR("dsh");
    }

    auto on_unreal_init() -> void override
    {
        g_event_fname = RC::Unreal::FName(L"InpActEvt_IA_PrimaryUse_K2Node_EnhancedInputActionEvent_1");

        RC::Unreal::Hook::FCallbackOptions pre_opts{};
        pre_opts.OwnerModName = STR("RoN_ObstructionFire");
        pre_opts.HookName = STR("ObstructionSpoof");

        RC::Unreal::Hook::RegisterProcessEventPreCallback(
            [](RC::Unreal::Hook::TCallbackIterationData<void>&, RC::Unreal::UObject* Context,
               RC::Unreal::UFunction* Function, void*) {
                if (!match_fire_input(Context, Function))
                {
                    return;
                }

                auto* pawn = read_obj_prop(Context, L"Pawn");
                if (pawn == nullptr)
                {
                    return;
                }
                const bool user_low = read_bool(pawn, L"bUserLowReady");
                const bool forced = read_bool(pawn, L"bForceLowReady");
                const bool point_up = read_bool(pawn, L"bLowReadyPointUp");
                const bool point_down = read_bool(pawn, L"bLowReadyPointDown");

                // 手动/强制姿态不处理，保留游戏原版的近战/枪托
                if (user_low || forced)
                {
                    return;
                }

                // 遇障：临时清除方向标记，让控制器走开火分支
                if (!point_up && !point_down)
                {
                    return;
                }
                auto* up = bool_prop_ptr(pawn, L"bLowReadyPointUp");
                auto* down = bool_prop_ptr(pawn, L"bLowReadyPointDown");
                g_saved_up = point_up;
                g_saved_down = point_down;
                if (up != nullptr)
                {
                    *up = false;
                }
                if (down != nullptr)
                {
                    *down = false;
                }
                g_pending_restore = true;
                g_pending_pawn = pawn;
            },
            pre_opts);

        RC::Unreal::Hook::FCallbackOptions post_opts{};
        post_opts.OwnerModName = STR("RoN_ObstructionFire");
        post_opts.HookName = STR("ObstructionSpoofRestore");

        RC::Unreal::Hook::RegisterProcessEventPostCallback(
            [](RC::Unreal::Hook::TCallbackIterationData<void>&, RC::Unreal::UObject*, RC::Unreal::UFunction* Function,
               void*) {
                if (!g_pending_restore || g_pending_pawn == nullptr)
                {
                    return;
                }
                if (Function != g_fire_input)
                {
                    return;
                }
                auto* up = bool_prop_ptr(g_pending_pawn, L"bLowReadyPointUp");
                auto* down = bool_prop_ptr(g_pending_pawn, L"bLowReadyPointDown");
                if (up != nullptr && g_saved_up)
                {
                    *up = true;
                }
                if (down != nullptr && g_saved_down)
                {
                    *down = true;
                }
                g_pending_restore = false;
                g_pending_pawn = nullptr;
            },
            post_opts);
    }
};

extern "C"
{
    __declspec(dllexport) RC::CppUserModBase* start_mod()
    {
        return new ObstructionFireMod();
    }

    __declspec(dllexport) void uninstall_mod(RC::CppUserModBase* mod)
    {
        delete mod;
    }
}
