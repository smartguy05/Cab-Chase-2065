#include "CabContentParts.h"

#include "Algo/AllOf.h"
#include "CabUnits.h"
#include "Misc/Paths.h"

// The checks of content/check_data.py and content/map/check_map.py that matter to a pack. Our own content goes
// through them too. Types, signs and needed fields are checked while merging.

using namespace CabContent;

namespace
{
	/**
	 * Fields that name something else. Target is a table, or one of these: @place is a place or a point of the
	 * route network, @rider a fare or one of the help, @person anybody with a name in subtitles.
	 */
	struct FLink
	{
		const TCHAR* Table;
		const TCHAR* Path;
		const TCHAR* Target;
	};
	const FLink Links[] = {
		{TEXT("fares/fares"), TEXT("voices[]"), TEXT("@person")},
		{TEXT("fares/fares"), TEXT("first_mission"), TEXT("missions")},
		{TEXT("fares/fares"), TEXT("faction"), TEXT("@faction")},
		{TEXT("fares/help"), TEXT("voices[]"), TEXT("@person")},
		{TEXT("fares/help"), TEXT("first_mission"), TEXT("missions")},
		{TEXT("fares/help"), TEXT("faction"), TEXT("@faction")},
		{TEXT("fares/ordinary_passengers"), TEXT("opens_after"), TEXT("missions")},
		{TEXT("fares/ordinary_passengers"), TEXT("waits_at[]"), TEXT("map/places/places")},
		{TEXT("fares/small_parts"), TEXT("mission"), TEXT("missions")},
		{TEXT("fares"), TEXT("kept_back_on_first_ride[]"), TEXT("fares/fares")},
		{TEXT("fares"), TEXT("name_hidden_until.*"), TEXT("missions")},

		{TEXT("jobs/templates"), TEXT("type"), TEXT("@job")},
		{TEXT("jobs/templates"), TEXT("fare"), TEXT("@rider")},
		{TEXT("jobs/templates"), TEXT("faction"), TEXT("@faction")},
		{TEXT("jobs/templates"), TEXT("opens_after"), TEXT("missions")},
		{TEXT("jobs/templates"), TEXT("closes_after"), TEXT("missions")},
		{TEXT("jobs/templates"), TEXT("cargo"), TEXT("@cargo")},
		{TEXT("jobs/templates"), TEXT("from[]"), TEXT("@stop")},
		{TEXT("jobs/templates"), TEXT("to[]"), TEXT("@stop")},
		{TEXT("jobs/templates"), TEXT("stops[]"), TEXT("@stop")},
		{TEXT("jobs/templates"), TEXT("journeys[][]"), TEXT("@stop")},

		{TEXT("lessons/lessons"), TEXT("teacher"), TEXT("@person")},
		{TEXT("lessons/lessons"), TEXT("opens_after"), TEXT("missions")},
		{TEXT("lessons/lessons"), TEXT("steps[].place"), TEXT("@place")},
		{TEXT("lessons/lessons"), TEXT("steps[].any_of[]"), TEXT("@place")},
		{TEXT("lessons/lessons"), TEXT("steps[].gate"), TEXT("@place")},
		{TEXT("lessons/lessons"), TEXT("steps[].must_play[]"), TEXT("script")},

		{TEXT("map/districts/districts"), TEXT("layer"), TEXT("map/districts/layers")},
		{TEXT("map/freight_ways/ways"), TEXT("layer"), TEXT("map/districts/layers")},
		{TEXT("map/train_ways/ways"), TEXT("layer"), TEXT("map/districts/layers")},
		{TEXT("map/places/places"), TEXT("layer"), TEXT("map/districts/layers")},
		{TEXT("map/places/places"), TEXT("district"), TEXT("map/districts/districts")},
		{TEXT("map/places/places"), TEXT("name_before.until"), TEXT("missions")},
		{TEXT("map/places/places"), TEXT("line"), TEXT("map/routes/lines")},
		{TEXT("map/places/places"), TEXT("faction"), TEXT("@faction")},
		{TEXT("map/places/places"), TEXT("station"), TEXT("radio/stations")},
		{TEXT("map/places/places"), TEXT("group"), TEXT("records/groups")},
		{TEXT("map/places/places"), TEXT("from_mission"), TEXT("missions")},
		{TEXT("map/routes/points"), TEXT("layer"), TEXT("map/districts/layers")},
		{TEXT("map/routes/points"), TEXT("district"), TEXT("map/districts/districts")},
		{TEXT("map/routes/points"), TEXT("joins"), TEXT("map/routes/lines")},
		{TEXT("map/routes/lines"), TEXT("from"), TEXT("map/routes/points")},
		{TEXT("map/routes/lines"), TEXT("to"), TEXT("map/routes/points")},
		{TEXT("map/routes/lines"), TEXT("watched_by[]"), TEXT("map/places/places")},

		{TEXT("radio/stations"), TEXT("layer"), TEXT("map/districts/layers")},
		{TEXT("radio/stations"), TEXT("on_air_from"), TEXT("missions")},
		{TEXT("radio/stations"), TEXT("songs[]"), TEXT("music/tracks")},
		{TEXT("radio"), TEXT("no_adverts_on[]"), TEXT("radio/stations")},
		{TEXT("radio"), TEXT("traffic_read_by.*"), TEXT("radio/stations")},
		{TEXT("radio"), TEXT("replay_in_garage[]"), TEXT("script")},
		{TEXT("radio"), TEXT("clock_lines[].line"), TEXT("script")},
		{TEXT("radio"), TEXT("beside_songs[].line"), TEXT("script")},
		{TEXT("radio"), TEXT("beside_songs[].after"), TEXT("music/tracks")},
		{TEXT("radio"), TEXT("beside_songs[].before"), TEXT("music/tracks")},
		{TEXT("radio"), TEXT("song_times[].song"), TEXT("music/tracks")},
		{TEXT("radio"), TEXT("song_times[].not_during[]"), TEXT("missions")},
		{TEXT("radio"), TEXT("quiet_period.from"), TEXT("missions")},
		{TEXT("radio"), TEXT("quiet_period.until"), TEXT("missions")},
		{TEXT("radio"), TEXT("quiet_period.no_songs_on[]"), TEXT("radio/stations")},
		{TEXT("music"), TEXT("test[]"), TEXT("music/tracks")},

		{TEXT("records/groups"), TEXT("appears_after"), TEXT("missions")},
		{TEXT("records/groups"), TEXT("silent_after"), TEXT("missions")},
		{TEXT("records/groups"), TEXT("known_after"), TEXT("missions")},
		{TEXT("records/records"), TEXT("group"), TEXT("records/groups")},
		{TEXT("records/records"), TEXT("known_after"), TEXT("missions")},
		{TEXT("records"), TEXT("all_found.place"), TEXT("@place")},
		{TEXT("records"), TEXT("all_found.returns[]"), TEXT("records/records")},
		{TEXT("stills/sets"), TEXT("pictures[].lines[]"), TEXT("script")},

		{TEXT("missions"), TEXT("fare"), TEXT("fares/fares")},
		{TEXT("missions"), TEXT("start.place"), TEXT("@place")},
		{TEXT("missions"), TEXT("opens_layer"), TEXT("@layer")},
		{TEXT("missions"), TEXT("reputation"), TEXT("@faction")},
		{TEXT("missions"), TEXT("blind_cameras[]"), TEXT("map/places/places")},
		{TEXT("missions"), TEXT("afterwards[].place"), TEXT("@place")},
		{TEXT("missions"), TEXT("after_in_cab.place"), TEXT("@place")},
		{TEXT("missions"), TEXT("after_in_cab.plays"), TEXT("script")},
		{TEXT("missions"), TEXT("after_ride.stops[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("after_stills"), TEXT("stills/sets")},
		{TEXT("missions"), TEXT("after_stills.*"), TEXT("stills/sets")},
		{TEXT("missions"), TEXT("board_note"), TEXT("text")},
		{TEXT("missions"), TEXT("steps[].place"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].gate"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].said"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].any_of[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].suggest[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].places[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].checks_at[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].police_at"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].jobs[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].options.*"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].people_at.*"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].lamp_lane[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].course[].rings[]"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].course[].fall_to"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].course[].finish"), TEXT("@place")},
		{TEXT("missions"), TEXT("steps[].from[]"), TEXT("fares/fares")},
		{TEXT("missions"), TEXT("steps[].people[]"), TEXT("@person")},
		{TEXT("missions"), TEXT("steps[].people_at"), TEXT("@person")},
		{TEXT("missions"), TEXT("steps[].officer"), TEXT("@person")},
		{TEXT("missions"), TEXT("steps[].police"), TEXT("@unit")},
		{TEXT("missions"), TEXT("steps[].approach.unit"), TEXT("@unit")},
		{TEXT("missions"), TEXT("steps[].spawn.shut_lines[]"), TEXT("map/routes/lines")},
		{TEXT("missions"), TEXT("steps[].stills"), TEXT("stills/sets")},
		{TEXT("missions"), TEXT("steps[].teaches[]"), TEXT("prompts/prompts")},
		{TEXT("missions"), TEXT("steps[].must_play[]"), TEXT("script")},
		{TEXT("missions"), TEXT("steps[].plays"), TEXT("script")},
		{TEXT("missions"), TEXT("steps[].radio"), TEXT("radio/stations")},

		{TEXT("tuning"), TEXT("pay.missions"), TEXT("missions")},
		{TEXT("tuning"), TEXT("id.tracked_from"), TEXT("missions")},
		{TEXT("tuning"), TEXT("layers_open.*"), TEXT("missions")},
		{TEXT("tuning"), TEXT("sweeper.from_mission"), TEXT("missions")},
		{TEXT("tuning"), TEXT("sweeper.line"), TEXT("map/routes/lines")},
		{TEXT("tuning"), TEXT("sweeper.shakes_off[]"), TEXT("@unit")},
		{TEXT("tuning"), TEXT("foreman_habits.mission"), TEXT("missions")},
		{TEXT("tuning"), TEXT("spine.opens"), TEXT("missions")},
		{TEXT("tuning"), TEXT("dialogue.nana_after.from"), TEXT("missions")},
		{TEXT("tuning"), TEXT("dialogue.nobody_remarks.silent[]"), TEXT("@person")},
		{TEXT("tuning"), TEXT("police.varga.unit"), TEXT("@unit")},
		{TEXT("tuning"), TEXT("police.tolliver.unit"), TEXT("@unit")},
		{TEXT("tuning"), TEXT("help.favours.*.layer"), TEXT("map/districts/layers")},
		{TEXT("tuning"), TEXT("help.favours.*.keeps_on_board"), TEXT("jobs/templates")},
		{TEXT("tuning"), TEXT("help.favours.*.not_with[]"), TEXT("fares/fares")},
	};

	/** Fields whose words only mean something because the game has code for them. A pack may use ours, and no others. */
	struct FWordField
	{
		const TCHAR* Table;
		const TCHAR* Path;
		const TCHAR* Group;
	};
	const FWordField WordFields[] = {
		{TEXT("missions"), TEXT("steps[].type"), TEXT("step")},
		{TEXT("lessons/lessons"), TEXT("steps[].type"), TEXT("step")},
		{TEXT("jobs"), TEXT("types.*.steps[].type"), TEXT("step")},
		{TEXT("missions"), TEXT("fail_if[]"), TEXT("fail")},
		{TEXT("jobs"), TEXT("types.*.fail_if[]"), TEXT("fail")},
		{TEXT("missions"), TEXT("start.weather"), TEXT("weather")},
		{TEXT("missions"), TEXT("steps[].police_mode"), TEXT("police_mode")},
		{TEXT("missions"), TEXT("mutes[]"), TEXT("mutes")},
		{TEXT("fares/fares"), TEXT("quirk"), TEXT("quirk")},
		{TEXT("fares/fares"), TEXT("assist"), TEXT("assist")},
		{TEXT("fares/ordinary_passengers"), TEXT("complication"), TEXT("complication")},
		{TEXT("cabs"), TEXT("trait"), TEXT("trait")},
		{TEXT("accessories"), TEXT("type"), TEXT("accessory")},
		{TEXT("text"), TEXT("kind"), TEXT("text")},
		{TEXT("map/places/places"), TEXT("kind"), TEXT("place")},
		{TEXT("map/places/places"), TEXT("hiding"), TEXT("hiding")},
		{TEXT("map/places/places"), TEXT("set"), TEXT("set")},
		{TEXT("map/routes/lines"), TEXT("kind"), TEXT("line")},
		{TEXT("map/routes/lines"), TEXT("type"), TEXT("alley")},
		{TEXT("billboards/billboard_only"), TEXT("shape"), TEXT("billboard")},
		{TEXT("stills/sets"), TEXT("pictures[].dell"), TEXT("dell")},
	};

	/** Endings of a trigger that say when it counts. */
	const TCHAR* TriggerRules[] = {TEXT(":if:"), TEXT(":unless:"), TEXT(":stage:"), TEXT(":since:")};

	FString BeforeColon(const FString& Text)
	{
		int32 Colon;
		return Text.FindChar(':', Colon) ? Text.Left(Colon) : Text;
	}

	/** The {blanks} in a text. False if a bracket is left open. */
	bool FindBlanks(const FString& Text, TArray<FString>& Out, FString& Rest)
	{
		int32 Open = INDEX_NONE;
		for (int32 At = 0; At < Text.Len(); ++At)
		{
			if (Text[At] == '{')
			{
				if (Open != INDEX_NONE)
				{
					return false;
				}
				Open = At;
			}
			else if (Text[At] == '}')
			{
				if (Open == INDEX_NONE)
				{
					return false;
				}
				Out.Add(Text.Mid(Open + 1, At - Open - 1));
				Open = INDEX_NONE;
			}
			else if (Open == INDEX_NONE)
			{
				Rest.AppendChar(Text[At]);
			}
		}
		return Open == INDEX_NONE;
	}

	/** Characters as a person counts them, more or less: a pair of halves is one. */
	int32 Length(const FString& Text)
	{
		int32 Count = 0;
		for (const TCHAR Letter : Text)
		{
			Count += Letter < 0xDC00 || Letter > 0xDFFF;
		}
		return Count;
	}

	/**
	 * What many lines of one pack ask for again and again. Each is worked out once, because a large pack has a hundred
	 * thousand lines and as many steps, and looking through all the steps for each line would take an hour.
	 */
	struct FKnown
	{
		TMap<const FCabItem*, FCabWords> Steps;   // By mission. Null for the side jobs
		TMap<const FCabItem*, FCabWords> Options; // By mission
		TCabMap<bool> HasMission;                 // By the name of a script file
		TOptional<FCabWords> Factions;
	};

	struct FChecker
	{
		const FCabState& State;
		const FCabModel& Model;
		const FCabGiven& Given;
		FCabFault& Fault;
		FKnown& Known;
		const FCabItem* Item = nullptr; // As it is after merging. Null for loose values

		bool Bad(ECabPackProblem Problem, const FString& Id = FString()) { return Fault.Set(Problem, Given.File, Id.IsEmpty() ? Given.Id : Id); }

		FCabValue Of(const TCHAR* Field) const { return Get(Item->Fields, Field); }
		FString TextOf(const TCHAR* Field) const { return AsText(Of(Field)); }
		double NumberOf(const TCHAR* Field) const { return Item->Number(Field).Get(0); }

		/** Only what a pack gives is its fault. Another pack may have changed the rest. */
		bool Gives(std::initializer_list<const TCHAR*> Fields) const
		{
			for (const TCHAR* Field : Fields)
			{
				if (Get(Given.Fields, Field))
				{
					return true;
				}
			}
			return false;
		}

		/** Whether our own content uses this word in this kind of place. */
		bool Knows(const FString& Group, const FString& Word) const
		{
			const FCabWords* Words = Model.Words.Find(Group);
			return Words && Words->Contains(Word);
		}

		bool IsPlace(const FString& Id) const { return State.Find(TEXT("map/places/places"), Id) || State.Find(TEXT("map/routes/points"), Id); }

		bool HasName(const TCHAR* File, const TCHAR* Path, const FString& Name) const { return Get(AsObject(State.Value(File, Path)), Name).IsValid(); }

		bool IsFaction(const FString& Id) const
		{
			if (!Known.Factions)
			{
				FCabWords& All = Known.Factions.Emplace();
				for (const FCabValue& One : AsList(State.Value(TEXT("tuning"), TEXT("reputation.factions"))))
				{
					All.Add(AsText(One));
				}
			}
			return Known.Factions->Contains(Id);
		}

		bool Exists(const FString& Target, const FString& Id) const
		{
			if (Target[0] != '@')
			{
				return State.Find(Target, Id) != nullptr;
			}
			if (Target == TEXT("@place"))
			{
				return IsPlace(Id);
			}
			if (Target == TEXT("@stop"))
			{
				const FString Any = TEXT("stops:");
				return Id.StartsWith(Any, ESearchCase::CaseSensitive) ? State.Find(TEXT("map/districts/layers"), Id.RightChop(Any.Len())) != nullptr : IsPlace(Id);
			}
			if (Target == TEXT("@rider"))
			{
				return State.Find(TEXT("fares/fares"), Id) || State.Find(TEXT("fares/help"), Id);
			}
			return Target == TEXT("@person") ? HasName(TEXT("fares"), TEXT("subtitle_names"), Id)
				: Target == TEXT("@faction") ? IsFaction(Id)
				: Target == TEXT("@unit") ? HasName(TEXT("tuning"), TEXT("police.units"), Id)
				: Target == TEXT("@layer") ? HasName(TEXT("tuning"), TEXT("layers_open"), Id)
				: Target == TEXT("@job") ? HasName(TEXT("jobs"), TEXT("types"), Id)
				: Target == TEXT("@cargo") && HasName(TEXT("jobs"), TEXT("cargo"), Id);
		}

		bool CheckLinks()
		{
			for (const FLink& Link : Links)
			{
				if (!Given.Table.Equals(Link.Table, ESearchCase::CaseSensitive))
				{
					continue;
				}
				for (const FCabValue& Value : Collect(Given.Fields, Link.Path))
				{
					TArray<FString> Ids;
					if (Value->Type == EJson::String)
					{
						Ids.Add(AsText(Value));
					}
					else if (const FCabObject Object = AsObject(Value); Object && !FString(Link.Path).StartsWith(TEXT("after_stills")))
					{
						// The names in it are the IDs, such as "police": {"drip": 2}
						for (const auto& Field : Object->Values)
						{
							Ids.Add(FString(Field.Key.ToView()));
						}
					}
					for (const FString& Id : Ids)
					{
						if (!Exists(Link.Target, Id))
						{
							return Bad(ECabPackProblem::BadReference, Given.Id.IsEmpty() ? FString(Link.Path) : Given.Id);
						}
					}
				}
			}
			for (const FWordField& Field : WordFields)
			{
				if (Given.Table.Equals(Field.Table, ESearchCase::CaseSensitive))
				{
					for (const FCabValue& Value : Collect(Given.Fields, Field.Path))
					{
						const FString Word = BeforeColon(AsText(Value));
						if (!Word.IsEmpty() && !Knows(Field.Group, Word))
						{
							return Bad(ECabPackProblem::BadReference, Given.Id.IsEmpty() ? FString(Field.Path) : Given.Id);
						}
					}
				}
			}
			return true;
		}

		/** Names and titles, wherever they are. */
		bool CheckNames()
		{
			for (const TCHAR* Field : {TEXT("name"), TEXT("title"), TEXT("slogan"), TEXT("looks"), TEXT("text"), TEXT("rule")})
			{
				const FCabValue Value = Get(Given.Fields, Field);
				if (Value && Value->Type == EJson::String && !CanBeShown(AsText(Value), 160))
				{
					return Bad(ECabPackProblem::BadText);
				}
			}
			return true;
		}

		bool CheckNumber(const TCHAR* Field, bool bWhole, double Least, double Most)
		{
			const FString Text = AsText(Get(Given.Fields, Field));
			if (Text.IsEmpty())
			{
				return true;
			}
			if (!IsPlainNumber(Text) || (bWhole && Text.Contains(TEXT("."))))
			{
				return Bad(ECabPackProblem::WrongType);
			}
			const double Number = FCString::Atod(*Text);
			return (Number >= Least && Number <= Most) || Bad(ECabPackProblem::OutOfRange);
		}

		bool CheckUnlock()
		{
			const FString Unlock = AsText(Get(Given.Fields, TEXT("unlock")));
			const FString Kind = BeforeColon(Unlock);
			const FString What = Unlock.RightChop(Kind.Len() + 1);
			auto IsKind = [&Kind](const TCHAR* One) { return Kind.Equals(One, ESearchCase::CaseSensitive); };
			if (Unlock.IsEmpty() || (What.IsEmpty() && (IsKind(TEXT("start")) || IsKind(TEXT("shop")))))
			{
				return true;
			}
			if (IsKind(TEXT("mission")))
			{
				return State.Find(TEXT("missions"), What) || Bad(ECabPackProblem::BadReference);
			}
			if (IsKind(TEXT("rank")))
			{
				const FString Reward = AsText(Get(AsObject(State.Value(TEXT("tuning"), TEXT("rank_rewards"))), What));
				return Reward.Equals(Given.Id, ESearchCase::CaseSensitive) || Bad(ECabPackProblem::BadReference);
			}
			int32 Colon;
			if (!IsKind(TEXT("reputation")) || !What.FindLastChar(':', Colon) || !IsFaction(What.Left(Colon)))
			{
				return Bad(ECabPackProblem::BadReference);
			}
			const FString Trust = What.RightChop(Colon + 1);
			if (!IsPlainNumber(Trust))
			{
				return Bad(ECabPackProblem::WrongType);
			}
			const double Number = FCString::Atod(*Trust);
			return (Number > 0 && Number <= 100) || Bad(ECabPackProblem::OutOfRange);
		}

		/** stat_speed:+2; health:-10% */
		bool CheckEffects(const TCHAR* Field)
		{
			TArray<FString> Effects;
			AsText(Get(Given.Fields, Field)).ParseIntoArray(Effects, TEXT(";"));
			for (const FString& Each : Effects)
			{
				const FString Effect = Each.TrimStartAndEnd();
				const FString Name = BeforeColon(Effect);
				if (!Knows(Field, Name))
				{
					return Bad(ECabPackProblem::BadReference);
				}
				FString Value = Effect.RightChop(Name.Len() + 1);
				Value.RemoveFromEnd(TEXT("%"));
				if (!Value.StartsWith(TEXT("+-")))
				{
					Value.RemoveFromStart(TEXT("+"));
				}
				if (!IsPlainNumber(Value))
				{
					return Bad(ECabPackProblem::WrongType);
				}
				if (FMath::Abs(FCString::Atod(*Value)) > 1000000)
				{
					return Bad(ECabPackProblem::OutOfRange);
				}
			}
			return true;
		}

		bool CheckCab()
		{
			for (const TCHAR* Stat : {TEXT("speed"), TEXT("acceleration"), TEXT("handling"), TEXT("toughness"), TEXT("low_profile")})
			{
				if (!CheckNumber(Stat, true, 1, 10))
				{
					return false;
				}
			}
			for (const TCHAR* Size : {TEXT("width_m"), TEXT("height_m"), TEXT("length_m")})
			{
				if (!CheckNumber(Size, false, 0.1, 100))
				{
					return false;
				}
			}
			if (!CheckNumber(TEXT("slots_start"), true, 0, 100) || !CheckNumber(TEXT("slots_max"), true, 0, 100)
				|| !CheckNumber(TEXT("price"), true, 0, 1000000) || !CheckNumber(TEXT("repair_per_percent"), false, 0, 1000000))
			{
				return false;
			}
			if (Gives({TEXT("slots_start"), TEXT("slots_max")}) && NumberOf(TEXT("slots_start")) > NumberOf(TEXT("slots_max")))
			{
				return Bad(ECabPackProblem::OutOfRange);
			}
			return CheckUnlock() && CheckEffects(TEXT("trait_values"));
		}

		bool CheckAccessory()
		{
			return CheckEffects(TEXT("effects")) && CheckNumber(TEXT("uses"), true, 1, 100) && CheckNumber(TEXT("recharge_seconds"), false, 0, 1000000)
				&& CheckNumber(TEXT("price"), true, 0, 1000000) && CheckUnlock();
		}

		/** Two actions may not start with the same button. */
		bool CheckControl()
		{
			for (const bool bGamepad : {true, false})
			{
				const TCHAR* How = bGamepad ? TEXT("gamepad_how") : TEXT("keyboard_how");
				const TCHAR* Button = bGamepad ? TEXT("gamepad") : TEXT("keyboard");
				if (!Gives({How, Button}))
				{
					continue;
				}
				// On the gamepad, a tap and a hold of one button can be two actions
				auto Press = [How, Button, bGamepad](const FCabItem& One)
				{
					const FString Way = One.Text(How);
					const bool bOwn = bGamepad && (Way == TEXT("Tap") || Way == TEXT("Hold") || Way == TEXT("Move"));
					return (bOwn ? Way : FString()) + TEXT("|") + One.Text(Button);
				};
				for (const TSharedPtr<const FCabItem>& Other : State.Tables.FindChecked(TEXT("controls")).Items)
				{
					if (Other.Get() != Item && Press(*Other) == Press(*Item))
					{
						return Bad(ECabPackProblem::BadReference);
					}
				}
			}
			return true;
		}

		bool CheckMood()
		{
			for (const FCabValue& Moods : Collect(Given.Fields, TEXT("mood_multipliers")))
			{
				if (const FCabObject Object = AsObject(Moods))
				{
					for (const auto& Mood : Object->Values)
					{
						if (!Knows(TEXT("mood"), FString(Mood.Key.ToView())))
						{
							return Bad(ECabPackProblem::BadReference);
						}
					}
				}
			}
			return true;
		}

		int32 OrderOf(const FString& Mission) const
		{
			const int32* At = State.Tables.FindChecked(TEXT("missions")).Index.Find(Mission);
			return At ? *At : -1;
		}

		bool CheckJob()
		{
			const FString Type = TextOf(TEXT("type"));
			auto Has = [this](const TCHAR* Field) { const FCabValue Value = Of(Field); return Value && Value->Type != EJson::Null; };
			if (Gives({TEXT("fare"), TEXT("opens_after")}) && Has(TEXT("fare")))
			{
				const FString Fare = TextOf(TEXT("fare"));
				const FCabItem* Rider = State.Find(TEXT("fares/fares"), Fare);
				Rider = Rider ? Rider : State.Find(TEXT("fares/help"), Fare);
				bool bGives = false;
				if (!Rider || !Get(Rider->Fields, TEXT("side_jobs")) || !Get(Rider->Fields, TEXT("side_jobs"))->TryGetBool(bGives) || !bGives
					|| OrderOf(Rider->Text(TEXT("first_mission"))) > OrderOf(TextOf(TEXT("opens_after"))))
				{
					return Bad(ECabPackProblem::BadReference);
				}
			}
			if (Gives({TEXT("opens_after"), TEXT("closes_after")}) && Has(TEXT("closes_after")) && OrderOf(TextOf(TEXT("closes_after"))) <= OrderOf(TextOf(TEXT("opens_after"))))
			{
				return Bad(ECabPackProblem::OutOfRange);
			}
			if (!Gives({TEXT("type"), TEXT("fare"), TEXT("faction"), TEXT("cargo"), TEXT("journeys"), TEXT("limit_share"), TEXT("min_reputation"), TEXT("from"), TEXT("to")}))
			{
				return true;
			}
			const bool bWhole = (Type != TEXT("package") || Has(TEXT("cargo")) || Has(TEXT("fare")))
				&& (Type != TEXT("rush") || (Has(TEXT("journeys")) && Has(TEXT("limit_share"))))
				&& (Type != TEXT("errands") || Has(TEXT("stop_count")))
				&& (Type != TEXT("decoy") || (Has(TEXT("chase_s")) && Has(TEXT("pay_km"))))
				&& (Type == TEXT("rush") || Type == TEXT("decoy") || (Has(TEXT("from")) && Has(TEXT("to"))))
				&& (!Has(TEXT("min_reputation")) || Has(TEXT("faction")));
			return bWhole || Bad(ECabPackProblem::MissingField);
		}

		bool CheckSteps(bool bMission)
		{
			const TArray<FCabValue>& Steps = AsList(Get(Given.Fields, TEXT("steps")));
			if (!Gives({TEXT("steps")}))
			{
				return true;
			}
			FCabWords Ids, Options, Endings;
			bool bCheckpoint = false;
			for (const FCabValue& Value : Steps)
			{
				const FCabObject Step = AsObject(Value);
				const FString Id = AsText(Get(Step, TEXT("id")));
				if (Id.IsEmpty() || AsText(Get(Step, TEXT("type"))).IsEmpty())
				{
					return Bad(ECabPackProblem::MissingField);
				}
				if (Ids.Contains(Id))
				{
					return Bad(ECabPackProblem::BadMission);
				}
				Ids.Add(Id);
				bCheckpoint |= Get(Step, TEXT("checkpoint")).IsValid();
				if (const FCabObject Choices = AsObject(Get(Step, TEXT("options"))))
				{
					for (const auto& Choice : Choices->Values)
					{
						Options.Add(FString(Choice.Key.ToView()));
					}
				}
				const FString OnlyIf = AsText(Get(Step, TEXT("only_if")));
				if (!OnlyIf.IsEmpty() && AsText(Get(Step, TEXT("type"))) == TEXT("dropoff"))
				{
					Endings.Add(OnlyIf);
				}
				double Metres = 0, Least = 0;
				const FCabValue Spawn = Get(Step, TEXT("spawn_m")), Near = State.Value(TEXT("tuning"), TEXT("police.no_spawn_within_m"));
				if (Spawn && Near && Spawn->TryGetNumber(Metres) && Near->TryGetNumber(Least) && Metres < Least)
				{
					return Bad(ECabPackProblem::OutOfRange);
				}
			}
			for (const FCabValue& Value : Steps)
			{
				// Waiting for a choice that nobody makes would never finish
				const FString OnlyIf = AsText(Get(AsObject(Value), TEXT("only_if")));
				if (!OnlyIf.IsEmpty() && !Options.Contains(OnlyIf))
				{
					return Bad(ECabPackProblem::BadMission);
				}
			}
			for (const TPair<FString, bool>& Option : Options)
			{
				if (!Endings.Contains(Option.Key))
				{
					return Bad(ECabPackProblem::BadMission);
				}
			}
			const bool bEnds = !Steps.IsEmpty() && AsText(Get(AsObject(Steps.Last()), TEXT("type"))) == TEXT("dropoff");
			return (bEnds && (bCheckpoint || !bMission)) || Bad(ECabPackProblem::BadMission);
		}

		bool CheckMission()
		{
			if (Gives({TEXT("fare"), TEXT("passengers")}) && TextOf(TEXT("fare")).IsEmpty() && !Of(TEXT("passengers")))
			{
				return Bad(ECabPackProblem::MissingField);
			}
			for (const TCHAR* Percent : {TEXT("start.heat"), TEXT("start.id")})
			{
				double Number = 0;
				const FCabValue Value = Dig(Given.Fields, Percent);
				if (Value && Value->TryGetNumber(Number) && Number > 100)
				{
					return Bad(ECabPackProblem::OutOfRange);
				}
			}
			if (const FString Time = AsText(Dig(Given.Fields, TEXT("start.time_of_day"))); !Time.IsEmpty())
			{
				const FString Hours = Time.Left(2), Minutes = Time.Mid(3);
				if (Time.Len() != 5 || Time[2] != ':' || !Hours.IsNumeric() || !Minutes.IsNumeric() || FCString::Atoi(*Hours) > 23 || FCString::Atoi(*Minutes) > 59)
				{
					return Bad(ECabPackProblem::OutOfRange);
				}
			}
			return CheckSteps(true);
		}

		/** Two numbers in a list, the first less than the second. */
		static bool Range(const FCabValue& Value, double& Low, double& High)
		{
			const TArray<FCabValue>& List = AsList(Value);
			return List.Num() == 2 && List[0]->TryGetNumber(Low) && List[1]->TryGetNumber(High) && Low < High;
		}

		/** A place, a point or a freight way: inside the city, and at a floor of its own layer. */
		bool CheckPosition()
		{
			double Low = 0, High = 0;
			for (const TCHAR* Side : {TEXT("x"), TEXT("y")})
			{
				const TOptional<double> At = Item->Number(Side);
				if (Gives({Side}) && At.IsSet() && Range(State.Value(TEXT("map/districts"), FString(TEXT("city.")) + Side), Low, High) && (At.GetValue() < Low || At.GetValue() > High))
				{
					return Bad(ECabPackProblem::OutOfRange);
				}
			}
			const FCabItem* Layer = State.Find(TEXT("map/districts/layers"), TextOf(TEXT("layer")));
			if (!Gives({TEXT("floor"), TEXT("floors"), TEXT("layer")}) || !Layer || !Range(Get(Layer->Fields, TEXT("floors")), Low, High))
			{
				return true;
			}
			double Bottom = NumberOf(TEXT("floor")), Top = Bottom;
			if (Of(TEXT("floors")) && !Range(Of(TEXT("floors")), Bottom, Top))
			{
				return Bad(ECabPackProblem::OutOfRange);
			}
			return (Bottom >= Low && Top <= High) || Bad(ECabPackProblem::OutOfRange);
		}

		bool CheckLine()
		{
			if (!Gives({TEXT("from"), TEXT("to"), TEXT("length_m")}))
			{
				return true;
			}
			const FCabItem* From = State.Find(TEXT("map/routes/points"), TextOf(TEXT("from")));
			const FCabItem* To = State.Find(TEXT("map/routes/points"), TextOf(TEXT("to")));
			auto Metres = [](const FCabItem& Point)
			{
				return FVector(Point.Number(TEXT("x")).Get(0), Point.Number(TEXT("y")).Get(0), Point.Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
			};
			return !From || !To || NumberOf(TEXT("length_m")) >= FVector::Dist(Metres(*From), Metres(*To)) - 1 || Bad(ECabPackProblem::OutOfRange);
		}

		bool CheckStation()
		{
			double Low = 0, High = 0;
			if (Gives({TEXT("floors")}) && (!Range(Of(TEXT("floors")), Low, High) || Low < 0 || High > 1000))
			{
				return Bad(ECabPackProblem::OutOfRange);
			}
			return !Gives({TEXT("songs")}) || AsList(Of(TEXT("songs"))).Num() >= 6 || Bad(ECabPackProblem::OutOfRange);
		}

		bool CheckTrack()
		{
			auto Within = [this](const TCHAR* Field, double Least, double Most) { return !Gives({Field}) || (NumberOf(Field) >= Least && NumberOf(Field) <= Most); };
			return (Within(TEXT("seconds"), 10, 600) && Within(TEXT("bpm"), 30, 300)) || Bad(ECabPackProblem::OutOfRange);
		}

		/** Words with {blanks} that the game fills in. */
		bool CheckFilled(const FString& Text, int32 Longest, bool bPrompt)
		{
			TArray<FString> Blanks;
			FString Rest;
			const bool bWhole = FindBlanks(Text, Blanks, Rest) && !Text.IsEmpty() && Length(Text) <= Longest && Text == Text.TrimStartAndEnd();
			Rest.TrimStartAndEndInline(); // A text may be nothing but a blank
			if (!bWhole || (!Rest.IsEmpty() && !CanBeShown(Rest, Longest)))
			{
				return Bad(ECabPackProblem::BadText);
			}
			for (const FString& Blank : Blanks)
			{
				const bool bKnown = Blank.StartsWith(TEXT("=")) ? State.Value(TEXT("tuning"), Blank.RightChop(1)).IsValid()
					: Blank.StartsWith(TEXT("step:"), ESearchCase::CaseSensitive) || Knows(TEXT("blank"), Blank)
						|| (bPrompt && State.Find(TEXT("controls"), Blank));
				if (!bKnown)
				{
					return Bad(ECabPackProblem::BadText);
				}
			}
			return true;
		}

		bool CheckScreenText()
		{
			if (!Gives({TEXT("text"), TEXT("kind")}))
			{
				return true;
			}
			const FString Kind = TextOf(TEXT("kind"));
			const int32 Longest = Kind == TEXT("goal") ? 64 : Kind == TEXT("label") ? 44 : Kind == TEXT("button") ? 28 : Kind == TEXT("tick") ? 100 : 150;
			return CheckFilled(TextOf(TEXT("text")), Longest, false);
		}

		/** The mission or lesson that a file of lines belongs to. Null for the other files. */
		const FCabItem* StoryOf(const FString& Stem) const
		{
			if (const FCabItem* Ours = State.Find(TEXT("missions"), Stem))
			{
				return Ours;
			}
			const FString Id = BeforeColon(Given.Id) + TEXT(":") + Stem;
			return State.Find(TEXT("missions"), Id);
		}

		/** The steps that a line of this mission may name. Without a mission, those of the side jobs. */
		const FCabWords& StepsOf(const FCabItem* Story) const
		{
			if (const FCabWords* Done = Known.Steps.Find(Story))
			{
				return *Done;
			}
			FCabWords& Steps = Known.Steps.Add(Story);
			if (!Story)
			{
				for (const FCabValue& Id : Collect(State.Docs.FindRef(TEXT("jobs")), TEXT("types.*.steps[].id")))
				{
					Steps.Add(AsText(Id));
				}
				return Steps;
			}
			for (const TCHAR* Path : {TEXT("steps[].id"), TEXT("afterwards[].id"), TEXT("after_in_cab.id"), TEXT("after_ride.id")})
			{
				for (const FCabValue& Id : Collect(Story->Fields, Path))
				{
					Steps.Add(AsText(Id));
				}
			}
			return Steps;
		}

		/** The choices that a mission offers. */
		const FCabWords& OptionsOf(const FCabItem* Story) const
		{
			if (const FCabWords* Done = Known.Options.Find(Story))
			{
				return *Done;
			}
			FCabWords& All = Known.Options.Add(Story);
			for (const FCabValue& Options : Collect(Story->Fields, TEXT("steps[].options")))
			{
				if (const FCabObject Object = AsObject(Options))
				{
					for (const auto& Option : Object->Values)
					{
						All.Add(FString(Option.Key.ToView()));
					}
				}
			}
			return All;
		}

		/** Whether some mission is in a file with this name. */
		bool IsMissionFile(const FString& Stem) const
		{
			if (const bool* Done = Known.HasMission.Find(Stem))
			{
				return *Done;
			}
			return Known.HasMission.Add(Stem, State.Tables.FindChecked(TEXT("missions")).Items.ContainsByPredicate([&Stem](const TSharedPtr<const FCabItem>& One)
			{
				return FPaths::GetBaseFilename(One->File).Equals(Stem, ESearchCase::CaseSensitive);
			}));
		}

		bool IsKnownAnywhere(const FString& Id, const FCabItem* Story) const
		{
			for (const TPair<FString, FCabTable>& Table : State.Tables)
			{
				if (Table.Value.Index.Contains(Id))
				{
					return true;
				}
			}
			return Story && OptionsOf(Story).Contains(Id);
		}

		bool IsTrigger(const FString& Trigger, const FCabItem* Story) const
		{
			for (const TCHAR* Rule : TriggerRules)
			{
				const int32 At = Trigger.Find(Rule, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
				if (At > 0)
				{
					const FString When = Trigger.RightChop(At + FCString::Strlen(Rule));
					return IsTrigger(Trigger.Left(At), Story) && (Model.TriggerEnds.Contains(When) || IsKnownAnywhere(When, Story));
				}
			}
			const FString Head = BeforeColon(Trigger);
			const bool* bNumber = Model.TriggerHeads.Find(Head);
			if (!bNumber)
			{
				return false;
			}
			if (Head.Len() == Trigger.Len())
			{
				return true;
			}
			const FString Tail = Trigger.RightChop(Head.Len() + 1);
			return *bNumber ? IsPlainNumber(Tail) : Model.TriggerEnds.Contains(Tail) || IsKnownAnywhere(Tail, Story);
		}

		bool CheckSpoken()
		{
			const FString Stem = FPaths::GetBaseFilename(Given.File);
			const FCabItem* Story = StoryOf(Stem);
			const FCabWords* OwnSteps = Model.Words.Find(TEXT("steps of ") + Stem);
			if (!Story && !OwnSteps && !IsMissionFile(Stem))
			{
				// Lines for nothing. Another pack's mission has them in a file of the same name
				return Bad(ECabPackProblem::BadReference);
			}
			const FString Speaker = AsText(Get(Given.Fields, TEXT("speaker")));
			if (!Speaker.IsEmpty() && !Knows(TEXT("speaker"), Speaker) && !HasName(TEXT("fares"), TEXT("subtitle_names"), Speaker))
			{
				return Bad(ECabPackProblem::BadReference);
			}
			const FString Step = AsText(Get(Given.Fields, TEXT("step")));
			if (!Step.IsEmpty() && !(OwnSteps && OwnSteps->Contains(Step)) && (Story || OwnSteps))
			{
				const bool bAnytime = Story && (Step == TEXT("any") || Step == TEXT("fail") || Step == TEXT("bonus") || Step == TEXT("after"));
				const bool bHasSteps = Story || Stem == TEXT("jobs");
				if (!bAnytime && !(bHasSteps && StepsOf(Story).Contains(Step)))
				{
					return Bad(ECabPackProblem::BadReference);
				}
			}
			const FString Trigger = AsText(Get(Given.Fields, TEXT("trigger")));
			if (!Trigger.IsEmpty() && (Trigger.Len() > 200 || !IsTrigger(Trigger, Story)))
			{
				return Bad(ECabPackProblem::BadReference);
			}
			const FString Text = AsText(Get(Given.Fields, TEXT("text")));
			return Text.IsEmpty() || CanBeShown(Text, Stem == TEXT("radio") ? 280 : 160) || Bad(ECabPackProblem::BadText);
		}

		bool CheckLoose()
		{
			if (Given.Table == TEXT("fares"))
			{
				for (const FCabValue& Name : Collect(Given.Fields, TEXT("subtitle_names.*")))
				{
					if (!CanBeShown(AsText(Name), 44))
					{
						return Bad(ECabPackProblem::BadText, TEXT("subtitle_names"));
					}
				}
			}
			if (Given.Table == TEXT("tuning") && Dig(Given.Fields, TEXT("reputation.factions")))
			{
				// Everything else still names ours
				for (const TPair<FString, bool>& Faction : Model.Words.FindRef(TEXT("faction")))
				{
					if (!IsFaction(Faction.Key))
					{
						return Bad(ECabPackProblem::BadReference, TEXT("reputation.factions"));
					}
				}
			}
			return true;
		}

		bool Run()
		{
			if (!CheckLinks())
			{
				return false;
			}
			if (Given.Id.IsEmpty())
			{
				return CheckLoose();
			}
			Item = State.Find(Given.Table, Given.Id);
			const FString& Table = Given.Table;
			if (Table == TEXT("text"))
			{
				return CheckScreenText();
			}
			if (Table == TEXT("script"))
			{
				return CheckSpoken();
			}
			if (Table == TEXT("prompts/prompts"))
			{
				return !Gives({TEXT("text")}) || CheckFilled(TextOf(TEXT("text")), 115, true);
			}
			if (!CheckNames())
			{
				return false;
			}
			return Table == TEXT("cabs") ? CheckCab()
				: Table == TEXT("accessories") ? CheckAccessory()
				: Table == TEXT("controls") ? CheckControl()
				: Table == TEXT("missions") ? CheckMission()
				: Table == TEXT("lessons/lessons") ? CheckSteps(false)
				: Table == TEXT("jobs/templates") ? CheckJob()
				: Table == TEXT("radio/stations") ? CheckStation()
				: Table == TEXT("music/tracks") ? CheckTrack()
				: Table == TEXT("map/routes/lines") ? CheckLine()
				: Table.StartsWith(TEXT("fares/")) ? CheckMood()
				: Table.StartsWith(TEXT("map/")) && Table != TEXT("map/districts/layers") ? CheckPosition()
				: true;
		}
	};
}

bool CabContent::CanBeShown(const FString& Text, int32 Longest)
{
	const bool bPlain = Algo::AllOf(Text, [](TCHAR Letter) { return Letter >= 32 && !FCString::Strchr(TEXT("*_#<>"), Letter); });
	return bPlain && !Text.IsEmpty() && Length(Text) <= Longest && Text == Text.TrimStartAndEnd();
}

void CabContent::LearnWords(const TArray<FCabGiven>& Ours, FCabModel& Model)
{
	auto Learn = [&Model](const FString& Group, const FString& Word)
	{
		if (!Word.IsEmpty())
		{
			Model.Words.FindOrAdd(Group).Add(Word);
		}
	};
	for (const FCabGiven& One : Ours)
	{
		for (const FWordField& Field : WordFields)
		{
			if (One.Table == Field.Table)
			{
				for (const FCabValue& Value : Collect(One.Fields, Field.Path))
				{
					Learn(Field.Group, BeforeColon(AsText(Value)));
				}
			}
		}
		for (const TCHAR* Field : {TEXT("effects"), TEXT("trait_values")})
		{
			TArray<FString> Effects;
			AsText(Get(One.Fields, Field)).ParseIntoArray(Effects, TEXT(";"));
			for (const FString& Effect : Effects)
			{
				Learn(Field, BeforeColon(Effect.TrimStartAndEnd()));
			}
		}
		if (One.Table.StartsWith(TEXT("fares/")))
		{
			if (const FCabObject Moods = AsObject(Get(One.Fields, TEXT("mood_multipliers"))))
			{
				for (const auto& Mood : Moods->Values)
				{
					Learn(TEXT("mood"), FString(Mood.Key.ToView()));
				}
			}
		}
		if (One.Table == TEXT("text"))
		{
			TArray<FString> Blanks;
			FString Rest;
			FindBlanks(AsText(Get(One.Fields, TEXT("text"))), Blanks, Rest);
			for (const FString& Blank : Blanks)
			{
				Learn(TEXT("blank"), Blank);
			}
		}
		if (One.Table == TEXT("tuning"))
		{
			for (const FCabValue& Faction : Collect(One.Fields, TEXT("reputation.factions[]")))
			{
				Learn(TEXT("faction"), AsText(Faction));
			}
		}
		if (One.Table == TEXT("script"))
		{
			Learn(TEXT("speaker"), AsText(Get(One.Fields, TEXT("speaker"))));
			Learn(TEXT("steps of ") + FPaths::GetBaseFilename(One.File), AsText(Get(One.Fields, TEXT("step"))));
			FString Trigger = AsText(Get(One.Fields, TEXT("trigger")));
			for (bool bAgain = true; bAgain;)
			{
				bAgain = false;
				for (const TCHAR* Rule : TriggerRules)
				{
					const int32 At = Trigger.Find(Rule, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
					if (At > 0)
					{
						Model.TriggerEnds.Add(Trigger.RightChop(At + FCString::Strlen(Rule)));
						Trigger.LeftInline(At);
						bAgain = true;
						break;
					}
				}
			}
			const FString Head = BeforeColon(Trigger);
			const FString Tail = Trigger.RightChop(Head.Len() + 1);
			bool& bNumber = Model.TriggerHeads.FindOrAdd(Head, true);
			if (!Tail.IsEmpty())
			{
				bNumber &= IsPlainNumber(Tail);
				Model.TriggerEnds.Add(Tail);
			}
		}
	}
}

bool CabContent::Check(const FCabState& State, const FCabModel& Model, const TArray<FCabGiven>& Given, FCabFault& Fault)
{
	FKnown Known; // Nothing changes in State while this runs
	for (const FCabGiven& One : Given)
	{
		if (!FChecker{State, Model, One, Fault, Known}.Run())
		{
			return false;
		}
	}
	return true;
}
