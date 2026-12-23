#include "GlbFile.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace CabTest
{
	namespace
	{
		constexpr uint32 GlbMagic = 0x46546C67; // glTF
		constexpr uint32 JsonChunk = 0x4E4F534A;
		constexpr uint32 DataChunk = 0x004E4942;
		constexpr int32 Bytes8 = 5121, Bytes16 = 5123, Bytes32 = 5125, Floats = 5126; // Types of numbers

		using FObject = TSharedPtr<FJsonObject>;

		struct FReader
		{
			TArray<uint8> File;
			TConstArrayView<uint8> Data;
			FObject Json;
			FGlbModel Model;
			FString Why;

			bool Fail(const TCHAR* Reason)
			{
				Why = Why.IsEmpty() ? FString(Reason) : Why;
				return false;
			}

			uint32 Number(int64 At) const
			{
				uint32 Value;
				FMemory::Memcpy(&Value, File.GetData() + At, sizeof(Value));
				return Value;
			}

			// One object from one of the file's lists, or null.
			FObject Item(const TCHAR* List, int32 Index) const
			{
				const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
				const FObject* Found = nullptr;
				return Json->TryGetArrayField(List, Items) && Items->IsValidIndex(Index) && (*Items)[Index]->TryGetObject(Found) ? *Found : nullptr;
			}

			// The numbers of one accessor, as doubles. Places is how many each entry must have; Got is how many it has.
			bool ReadNumbers(int32 Index, int32 Least, int32 Most, TArray<double>& Out, int32& Got, int32& Count)
			{
				const FObject Accessor = Item(TEXT("accessors"), Index);
				int32 View = -1, Type = 0;
				double Offset = 0, ViewOffset = 0, ViewLength = 0, Stride = 0, Entries = 0;
				FString Shape;
				if (!Accessor || !Accessor->TryGetNumberField(TEXT("bufferView"), View) || !Accessor->TryGetNumberField(TEXT("componentType"), Type)
					|| !Accessor->TryGetNumberField(TEXT("count"), Entries) || !Accessor->TryGetStringField(TEXT("type"), Shape) || Accessor->HasField(TEXT("sparse")))
				{
					return Fail(TEXT("a list of numbers is missing or is of a kind this cannot read"));
				}
				const FObject Part = Item(TEXT("bufferViews"), View);
				double Buffer = 0;
				if (!Part || !Part->TryGetNumberField(TEXT("byteLength"), ViewLength) || (Part->TryGetNumberField(TEXT("buffer"), Buffer) && Buffer != 0))
				{
					return Fail(TEXT("a part of the data is missing"));
				}
				Accessor->TryGetNumberField(TEXT("byteOffset"), Offset);
				Part->TryGetNumberField(TEXT("byteOffset"), ViewOffset);
				Part->TryGetNumberField(TEXT("byteStride"), Stride);
				bool bScaled = false;
				Accessor->TryGetBoolField(TEXT("normalized"), bScaled);

				Got = Shape == TEXT("SCALAR") ? 1 : Shape == TEXT("VEC3") ? 3 : Shape == TEXT("VEC4") ? 4 : 0;
				const int32 Size = Type == Bytes8 ? 1 : Type == Bytes16 ? 2 : Type == Bytes32 || Type == Floats ? 4 : 0;
				if (Got < Least || Got > Most || Size == 0)
				{
					return Fail(TEXT("a list of numbers has a type this cannot read"));
				}
				Stride = Stride > 0 ? Stride : Got * Size;
				constexpr double Largest = 1e9;
				const double Sizes[] = {Offset, ViewOffset, ViewLength, Stride, Entries};
				for (const double Value : Sizes)
				{
					if (!(Value >= 0 && Value <= Largest) || Value != FMath::FloorToDouble(Value))
					{
						return Fail(TEXT("a size in it is wrong"));
					}
				}
				if (Entries < 1 || Stride < Got * Size || ViewOffset + ViewLength > Data.Num() || Offset + (Entries - 1) * Stride + Got * Size > ViewLength)
				{
					return Fail(TEXT("it says there is more data than there is"));
				}
				Count = int32(Entries);
				Out.SetNumUninitialized(Count * Got);
				const uint8* From = Data.GetData() + int64(ViewOffset) + int64(Offset);
				for (int32 I = 0; I < Count; ++I, From += int64(Stride))
				{
					for (int32 Part2 = 0; Part2 < Got; ++Part2)
					{
						const uint8* At = From + Part2 * Size;
						double& Value = Out[I * Got + Part2];
						if (Type == Floats)
						{
							float Real;
							FMemory::Memcpy(&Real, At, 4);
							if (!FMath::IsFinite(Real))
							{
								return Fail(TEXT("a number in it is not a real one"));
							}
							Value = Real;
						}
						else
						{
							uint32 Whole = 0;
							FMemory::Memcpy(&Whole, At, Size);
							Value = Whole / (bScaled ? (Type == Bytes8 ? 255.0 : Type == Bytes16 ? 65535.0 : 4294967295.0) : 1.0);
						}
					}
				}
				return true;
			}

			void Describe(FGlbPart& Part, int32 Index)
			{
				const FObject Material = Item(TEXT("materials"), Index);
				if (!Material)
				{
					return;
				}
				Material->TryGetStringField(TEXT("name"), Part.Material);
				const auto Colour = [](const FObject& From, const TCHAR* Field, FLinearColor& Out)
				{
					const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
					if (From->TryGetArrayField(Field, Values) && Values->Num() >= 3)
					{
						Out = FLinearColor(float((*Values)[0]->AsNumber()), float((*Values)[1]->AsNumber()), float((*Values)[2]->AsNumber()));
					}
				};
				Colour(Material, TEXT("emissiveFactor"), Part.Glow);
				const FObject* More = nullptr;
				const FObject* Stronger = nullptr;
				double Strength = 1;
				if (Material->TryGetObjectField(TEXT("extensions"), More) && (*More)->TryGetObjectField(TEXT("KHR_materials_emissive_strength"), Stronger))
				{
					(*Stronger)->TryGetNumberField(TEXT("emissiveStrength"), Strength);
				}
				Part.Glow *= float(Strength);
				const FObject* Surface = nullptr;
				if (Material->TryGetObjectField(TEXT("pbrMetallicRoughness"), Surface))
				{
					Colour(*Surface, TEXT("baseColorFactor"), Part.Colour);
					(*Surface)->TryGetNumberField(TEXT("metallicFactor"), Part.Metal);
					(*Surface)->TryGetNumberField(TEXT("roughnessFactor"), Part.Rough);
				}
			}

			bool ReadPart(const FObject& Primitive)
			{
				const FObject* Lists = nullptr;
				int32 Position = -1, Normal = -1, Colour = -1, Corners = -1, Material = -1, Mode = 4;
				Primitive->TryGetNumberField(TEXT("mode"), Mode);
				Primitive->TryGetNumberField(TEXT("material"), Material);
				if (Mode != 4 || Primitive->HasField(TEXT("targets")) || !Primitive->TryGetObjectField(TEXT("attributes"), Lists)
					|| !(*Lists)->TryGetNumberField(TEXT("POSITION"), Position) || !(*Lists)->TryGetNumberField(TEXT("NORMAL"), Normal) || !Primitive->TryGetNumberField(TEXT("indices"), Corners))
				{
					return Fail(TEXT("a mesh is not made of plain triangles with positions and normals"));
				}
				TArray<double> Positions, Normals, Colours, Indices;
				int32 Got = 0, Count = 0, NormalCount = 0, ColourCount = 0, IndexCount = 0, ColourPlaces = 0;
				if (!ReadNumbers(Position, 3, 3, Positions, Got, Count) || !ReadNumbers(Normal, 3, 3, Normals, Got, NormalCount) || !ReadNumbers(Corners, 1, 1, Indices, Got, IndexCount)
					|| ((*Lists)->TryGetNumberField(TEXT("COLOR_0"), Colour) && !ReadNumbers(Colour, 3, 4, Colours, ColourPlaces, ColourCount)))
				{
					return false;
				}
				if (NormalCount != Count || (ColourPlaces > 0 && ColourCount != Count) || IndexCount % 3 != 0)
				{
					return Fail(TEXT("the lists of a mesh do not have the same length"));
				}

				FGlbPart New;
				Describe(New, Material);
				FGlbPart* Part = Model.Parts.FindByPredicate([&](const FGlbPart& Other) { return Other.Material == New.Material; });
				Part = Part ? Part : &Model.Parts.Add_GetRef(MoveTemp(New));
				const int32 First = Part->Positions.Num();
				for (int32 I = 0; I < Count; ++I)
				{
					// glTF has y up and z to the right. Swapping them mirrors the shape, and that turns the
					// corners round into the order that Unreal needs.
					Part->Positions.Add(FVector3f(float(Positions[I * 3]), float(Positions[I * 3 + 2]), float(Positions[I * 3 + 1])));
					Part->Normals.Add(FVector3f(float(Normals[I * 3]), float(Normals[I * 3 + 2]), float(Normals[I * 3 + 1])));
					const double* C = ColourPlaces > 0 ? &Colours[I * ColourPlaces] : nullptr;
					Part->Colours.Add(C ? FLinearColor(float(C[0]), float(C[1]), float(C[2])) : FLinearColor::White);
				}
				for (const double Index : Indices)
				{
					if (Index >= Count)
					{
						return Fail(TEXT("a triangle has a corner that does not exist"));
					}
					Part->Triangles.Add(First + int32(Index));
				}
				return true;
			}

			// The place and all children of one node. Nothing may be moved, turned or stretched.
			bool ReadNode(int32 Index, int32 Depth)
			{
				const FObject Node = Item(TEXT("nodes"), Index);
				if (!Node || Depth > 32)
				{
					return Fail(TEXT("its list of parts is broken"));
				}
				const struct { const TCHAR* Field; TArray<double> Still; } Moves[] = {
					{TEXT("translation"), {0, 0, 0}}, {TEXT("rotation"), {0, 0, 0, 1}}, {TEXT("scale"), {1, 1, 1}},
					{TEXT("matrix"), {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}},
				};
				for (const auto& Move : Moves)
				{
					const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
					if (!Node->TryGetArrayField(Move.Field, Values))
					{
						continue;
					}
					bool bStill = Values->Num() == Move.Still.Num();
					for (int32 I = 0; bStill && I < Values->Num(); ++I)
					{
						bStill = FMath::IsNearlyEqual((*Values)[I]->AsNumber(), Move.Still[I], 1e-5);
					}
					if (!bStill)
					{
						return Fail(TEXT("a part is moved, turned or stretched. Apply that in Blender before exporting"));
					}
				}
				int32 Mesh = -1;
				if (Node->TryGetNumberField(TEXT("mesh"), Mesh))
				{
					const FObject Found = Item(TEXT("meshes"), Mesh);
					const TArray<TSharedPtr<FJsonValue>>* Primitives = nullptr;
					if (!Found || !Found->TryGetArrayField(TEXT("primitives"), Primitives))
					{
						return Fail(TEXT("a mesh is missing"));
					}
					for (const TSharedPtr<FJsonValue>& Value : *Primitives)
					{
						const FObject* Primitive = nullptr;
						if (!Value->TryGetObject(Primitive))
						{
							return Fail(TEXT("a mesh is broken"));
						}
						if (!ReadPart(*Primitive))
						{
							return false;
						}
					}
				}
				const TArray<TSharedPtr<FJsonValue>>* Children = nullptr;
				if (Node->TryGetArrayField(TEXT("children"), Children))
				{
					for (const TSharedPtr<FJsonValue>& Child : *Children)
					{
						if (!ReadNode(int32(Child->AsNumber()), Depth + 1))
						{
							return false;
						}
					}
				}
				return true;
			}

			bool Read(const FString& Path)
			{
				if (!FFileHelper::LoadFileToArray(File, *Path, FILEREAD_Silent))
				{
					Why = TEXT("Cannot read it");
					return false;
				}
				if (File.Num() < 20 || Number(0) != GlbMagic)
				{
					return Fail(TEXT("it is not a .glb file"));
				}
				if (Number(4) != 2)
				{
					return Fail(TEXT("its version is not 2"));
				}
				const int64 Length = Number(12);
				const int64 AfterText = 20 + Length;
				if (Number(8) != uint32(File.Num()) || Number(16) != JsonChunk || AfterText + 8 > File.Num() || Number(AfterText + 4) != DataChunk || AfterText + 8 + int64(Number(AfterText)) > File.Num())
				{
					return Fail(TEXT("it is not complete"));
				}
				Data = TConstArrayView<uint8>(File.GetData() + AfterText + 8, int32(Number(AfterText)));
				const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(File.GetData() + 20), int32(Length));
				if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(Text.Length(), Text.Get())), Json) || !Json)
				{
					return Fail(TEXT("its description is not valid JSON"));
				}
				int32 Shown = 0;
				Json->TryGetNumberField(TEXT("scene"), Shown);
				const FObject Scene = Item(TEXT("scenes"), Shown);
				const TArray<TSharedPtr<FJsonValue>>* Nodes = nullptr;
				if (!Scene || !Scene->TryGetArrayField(TEXT("nodes"), Nodes))
				{
					return Fail(TEXT("it has no scene"));
				}
				for (const TSharedPtr<FJsonValue>& Node : *Nodes)
				{
					if (!ReadNode(int32(Node->AsNumber()), 0))
					{
						return false;
					}
				}
				return !Model.Parts.IsEmpty() || Fail(TEXT("there is nothing in it"));
			}
		};
	}

	bool ReadGlb(const FString& Path, FGlbModel& Out, FString& Error)
	{
		Out.Parts.Reset();
		Error.Reset();
		FReader Reader;
		if (!Reader.Read(Path))
		{
			Error = FString::Printf(TEXT("%s: %s"), *Path, *Reader.Why);
			return false;
		}
		Out = MoveTemp(Reader.Model);
		return true;
	}
}
