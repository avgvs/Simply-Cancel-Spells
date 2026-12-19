// Simply Cancel Spells: pressing Ready/Sheathe (R) while a spell is being charged, held ready or concentrated
// cancels the spell and keeps the hands raised, instead of sheathing.
// Without a spell in the making, Ready/Sheathe works as always.

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#include <spdlog/sinks/basic_file_sink.h>

#include <Windows.h>

SKSEPluginInfo(
	.Version = REL::Version{ 1, 0, 1, 0 },
	.Name = "SimplyCancelSpells",
	.Author = "A.V.G.V.S",
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary);

namespace
{
	// ---------- Settings: Data\SKSE\Plugins\SimplyCancelSpells.ini ----------
	struct Settings
	{
		bool cancelCharging = true;       // a spell being charged, or charged and held ready (Fireball)
		bool cancelConcentration = true;  // a spell being concentrated (Flames, Healing)
		bool refundMagicka = false;       // give back the magicka of a cancelled spell (sheathing gives none back)
	} settings;

	void LoadSettings()
	{
		constexpr auto path = L"Data\\SKSE\\Plugins\\SimplyCancelSpells.ini";
		settings.cancelCharging = GetPrivateProfileIntW(L"General", L"bCancelCharging", 1, path) != 0;
		settings.cancelConcentration = GetPrivateProfileIntW(L"General", L"bCancelConcentration", 1, path) != 0;
		settings.refundMagicka = GetPrivateProfileIntW(L"General", L"bRefundMagicka", 0, path) != 0;
		SKSE::log::info("Settings: cancel charging {}, cancel concentration {}, refund magicka {}",
			settings.cancelCharging, settings.cancelConcentration, settings.refundMagicka);
	}

	void SetUpLog()
	{
		auto dir = SKSE::log::log_directory();
		if (!dir) {
			return;
		}
		auto file = *dir / "SimplyCancelSpells.log";
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(file.string(), true);
		auto log = std::make_shared<spdlog::logger>("log", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%H:%M:%S] %v");
	}

	// ---------- Is a spell in the making in this hand, and may it be cancelled? ----------
	bool ShouldCancel(RE::MagicCaster* a_caster)
	{
		if (!a_caster || !a_caster->currentSpell) {
			return false;
		}
		using State = RE::MagicCaster::State;
		const auto state = a_caster->state.get();
		switch (state) {
		case State::kUnk01:  // starting
		case State::kUnk02:  // starting to charge
		case State::kUnk04:  // about to start
		case State::kCharging:
		case State::kReady:  // charged, held ready to be let go
			if (settings.cancelCharging && a_caster->currentSpell->GetCastingType() != RE::MagicSystem::CastingType::kConcentration) {
				return true;
			}
			return settings.cancelConcentration && a_caster->currentSpell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration;
		case State::kCasting:  // a concentration spell flowing
			return settings.cancelConcentration && a_caster->currentSpell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration;
		default:  // none, or already being interrupted
			return false;
		}
	}

	// Cancels every spell in the making, in either hand. True = at least one was cancelled.
	bool CancelSpells(RE::PlayerCharacter* a_player)
	{
		bool cancelled = false;
		for (auto source : { RE::MagicSystem::CastingSource::kLeftHand, RE::MagicSystem::CastingSource::kRightHand }) {
			auto caster = a_player->GetMagicCaster(source);
			if (ShouldCancel(caster)) {
				SKSE::log::info("Cancelled {} in the {} hand (state {})",
					caster->currentSpell->GetName(),
					source == RE::MagicSystem::CastingSource::kLeftHand ? "left" : "right",
					static_cast<int>(caster->state.get()));
				caster->InterruptCast(settings.refundMagicka);
				cancelled = true;
			}
		}
		return cancelled;
	}

	// ---------- The hook: the game's handler of the Ready/Sheathe control ----------
	struct ReadyWeaponHook
	{
		static void ProcessButton(RE::ReadyWeaponHandler* a_this, RE::ButtonEvent* a_event, RE::PlayerControlsData* a_data)
		{
			// One press that cancelled a spell is swallowed whole, until the key is let go, so it never sheathes later.
			static bool swallowing = false;
			if (a_event) {
				if (swallowing) {
					if (!a_event->IsPressed()) {
						swallowing = false;
					}
					return;
				}
				if (a_event->IsDown()) {
					auto player = RE::PlayerCharacter::GetSingleton();
					if (player && player->AsActorState()->IsWeaponDrawn() && CancelSpells(player)) {
						swallowing = true;
						return;
					}
				}
			}
			_ProcessButton(a_this, a_event, a_data);
		}

		static inline REL::Relocation<decltype(ProcessButton)> _ProcessButton;

		static void Install()
		{
			// PlayerInputHandler::ProcessButton is vfunc 0x4. Skyrim 1.7.99 added two vfuncs before it
			// (motion gesture and sixaxis input), which moved it to 0x6.
			const bool   is1799 = REL::Module::get().version() >= REL::Version(1, 7, 99, 0);
			const auto   index = is1799 ? std::size_t{ 0x6 } : std::size_t{ 0x4 };
			REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_ReadyWeaponHandler[0] };
			_ProcessButton = vtbl.write_vfunc(index, ProcessButton);
			SKSE::log::info("Ready/Sheathe hook installed (vfunc 0x{:X})", index);
		}
	};
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetUpLog();
	SKSE::log::info("Simply Cancel Spells 1.0.1, game {}", a_skse->RuntimeVersion().string());
	LoadSettings();
	ReadyWeaponHook::Install();
	return true;
}
