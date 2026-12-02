function(synconv_cli_test name mode exit_code)
    add_test(NAME SynconvCli.${name}
        COMMAND "${CMAKE_COMMAND}"
            "-Dcli=$<TARGET_FILE:synconv>"
            "-Dtest_root=${CMAKE_CURRENT_BINARY_DIR}/cli-process-tests"
            "-Dtest_name=${name}"
            "-Dmode=${mode}"
            "-Dexit_code=${exit_code}"
            "-Dargs=${ARGN}"
            "-Dversion=${PROJECT_VERSION}"
            -P "${CMAKE_CURRENT_LIST_DIR}/cli_process_test.cmake")
endfunction()

synconv_cli_test(RoundTrip round_trip 0)
synconv_cli_test(SerializeConfigOptionsOnly serialized_schema 0)
synconv_cli_test(DefaultOutput default_output 0)
synconv_cli_test(LegacyVerboseDoesNotEnableLogging legacy_verbose 0)
synconv_cli_test(AcceptsUppercaseNormal success 0 generate --noise NORMAL 0 2)
synconv_cli_test(RootHelp help 0 --help)
synconv_cli_test(GenerateHelpBeforeMissingConfig help 0 generate -c missing.toml --help)
synconv_cli_test(CreateHelpBeforeOutput help 0 create-config --out result.toml --help)
synconv_cli_test(Version version 0 --version)

# Numeric CLI11 error codes distinguish a handled error from an aborted process.
synconv_cli_test(NoSubcommand error 106)
synconv_cli_test(TwoSubcommands error 109 create-config generate)
synconv_cli_test(UnknownArgument error 109 generate --not-an-option)
synconv_cli_test(OutputFlagIsCreateOnly error 109 generate --out result.toml)
synconv_cli_test(ConfigFlagIsGenerateOnly error 109 create-config -c example.toml)
synconv_cli_test(OnlyConvIsGenerateOnly error 109 create-config --only-conv)

synconv_cli_test(MissingInputFile error 103 generate -c missing.toml)
synconv_cli_test(InputIsDirectory error 103 -vv generate -c .)
synconv_cli_test(OutputIsDirectory error 103 -vv create-config --out .)
synconv_cli_test(MissingOutputParent error 103 -vv create-config --out missing/result.toml)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND EXISTS "/dev/full")
    synconv_cli_test(OutputWriteFails error 103 -vv create-config --out /dev/full)
endif()

synconv_cli_test(NegativeNormalDeviation error handled_error generate -n normal 3 -1)
synconv_cli_test(ReversedUniformRange error handled_error create-config -n uniform 5 4)
synconv_cli_test(ReversedAzimuthBounds error handled_error generate --bounds 25 20 -5 5)
synconv_cli_test(ReversedElevationBounds error handled_error create-config --bounds 10 20 5 -5)
synconv_cli_test(InvalidTomlNoise error_toml handled_error "noise=[\"normal\", 0, -1]")
synconv_cli_test(InvalidTomlBounds error_toml handled_error "bounds=[10, 20, 5, -5]")
synconv_cli_test(RejectFiveDegreeHorizontalStep error handled_error generate --bounds 0 1 0 1 --steps 5 1)
synconv_cli_test(RejectFiveDegreeVerticalStep error handled_error create-config --steps 1 5)
synconv_cli_test(RejectFiveDegreeHorizontalStepInToml error_toml handled_error "bounds=[0, 1, 0, 1]\nsteps=[5, 1]")
synconv_cli_test(RejectFiveDegreeVerticalStepInToml error_toml handled_error "bounds=[0, 1, 0, 1]\nsteps=[1, 5]")
synconv_cli_test(InvalidConfigLeavesExistingOutputIntact preserve_output handled_error)

synconv_cli_test(UnknownTomlKey error_toml handled_error "bitts=8")
synconv_cli_test(RejectEmptyBitDepthAlias error_toml 105 "b=")
synconv_cli_test(RejectEmptyUnknownShortKey error_toml 110 "z=")
synconv_cli_test(UnknownTomlSection error_toml handled_error "[unexpected]\nbits=16")
synconv_cli_test(RejectOnlyConvInToml error_toml handled_error "only-conv=true")
synconv_cli_test(RejectNestedConfigPath error_toml handled_error "config=\"another.toml\"")
synconv_cli_test(RejectOutputPathInToml error_toml handled_error "out=\"result.toml\"")
synconv_cli_test(RejectSparklineInToml error_toml handled_error "sparkline-conv=true")
synconv_cli_test(RejectNegativeSeed error handled_error generate --seed -1)
synconv_cli_test(RejectSeedOverflow error_toml handled_error "seed=4294967296")
synconv_cli_test(RejectDuplicateNumericSeed error_toml 110 "seed=3\nseed=5")
synconv_cli_test(RejectDuplicateEmptySeed error_toml 110 "seed=3\nseed=\"\"")
synconv_cli_test(RejectNumberAfterEmptySeed error_toml 110 "seed=\"\"\nbits=8\nseed=0")
synconv_cli_test(RejectTwoEmptySeeds error_toml 110 "seed=\"\"\nseed=\"\"")

# Six samples in row-major order. Only the fifth sample reaches the maximum.
# These are little-bit-first fields in 32-bit words, printed most significant byte first.
synconv_cli_test(Packed2Bits output 0 2 00000300)
synconv_cli_test(Packed3Bits output 0 3 00007000)
synconv_cli_test(Packed4Bits output 0 4 000f0000)
synconv_cli_test(Packed5Bits output 0 5 01f00000)
synconv_cli_test(Packed6Bits output 0 6 3f00000000000000)
synconv_cli_test(Packed7Bits output 0 7 f000000000000007)
synconv_cli_test(Packed8Bits output 0 8 00000000000000ff)
synconv_cli_test(Packed16Bits output 0 16 00000000000000000000ffff)
synconv_cli_test(Packed32Bits output 0 32 00000000000000000000000000000000ffffffff00000000)
synconv_cli_test(GaussianThroughCli output 0)
synconv_cli_test(TriangleThroughCli output 0)
synconv_cli_test(InclusiveGridDimensions output 0)
synconv_cli_test(SparklineExpandsShortProfile output 0)
synconv_cli_test(SparklinePoolsLongProfile output 0)
synconv_cli_test(SeededConfigRoundTrip output 0)
synconv_cli_test(DirectSeedMatchesConfig output 0)
if(UNIX AND EXISTS "/bin/sh" AND EXISTS "/dev/null")
    synconv_cli_test(GenerateReportsOutputFailure output 0)
    synconv_cli_test(GenerateReportsBrokenPipe output 0)
endif()
