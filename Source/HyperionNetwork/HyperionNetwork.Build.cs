using System;
using System.IO;
using UnrealBuildTool;

public class HyperionNetwork : ModuleRules
{
	public HyperionNetwork(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		CppStandard = CppStandardVersion.Cpp20;
		CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Off;
		CppCompileWarningSettings.UndefinedIdentifierWarningLevel = WarningLevel.Off;

		PublicDependencyModuleNames.AddRange(new string[] { "HyperionDomain" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Core" });

		string ProjectRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", ".."));
		string ProtocolDir = Path.Combine(ProjectRoot, "ThirdParty", "HyperionProtocol");
		string MetadataDir = Path.Combine(ProjectRoot, "Intermediate", "HyperionProtocol");
		string MetadataHeader = Path.Combine(MetadataDir, "ProtocolMetadata.h");

		string Version = File.ReadAllText(Path.Combine(ProtocolDir, "VERSION")).Trim();
		string SchemaSha256 = File.ReadAllText(Path.Combine(ProtocolDir, "SCHEMA_SHA256")).Trim();

		string ExpectedContent =
			"#pragma once\n\n" +
			"#include <string_view>\n\n" +
			"namespace hyperion::network {\n\n" +
			"inline constexpr std::string_view kExpectedProtocolVersion = \"" + Version + "\";\n" +
			"inline constexpr std::string_view kExpectedSchemaSha256 = \"" + SchemaSha256 + "\";\n\n" +
			"}\n";

		Directory.CreateDirectory(MetadataDir);
		if (!File.Exists(MetadataHeader) || File.ReadAllText(MetadataHeader) != ExpectedContent)
		{
			File.WriteAllText(MetadataHeader, ExpectedContent);
		}

		string FlatBuffersInclude = Environment.GetEnvironmentVariable("HYPERION_FLATBUFFERS_INCLUDE");
		if (string.IsNullOrWhiteSpace(FlatBuffersInclude))
		{
			FlatBuffersInclude = "C:/Unreal/Libraries/flatbuffers/include";
		}

		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Private"));
		PrivateIncludePaths.Add(MetadataDir);
		PrivateIncludePaths.Add(ProtocolDir);
		PrivateIncludePaths.Add(FlatBuffersInclude);

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PrivateDefinitions.Add("WIN32_LEAN_AND_MEAN");
			PrivateDefinitions.Add("NOMINMAX");
			PublicSystemLibraries.Add("ws2_32.lib");
		}
	}
}
