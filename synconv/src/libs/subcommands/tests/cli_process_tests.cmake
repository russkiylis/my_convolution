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
synconv_cli_test(InvalidConfigLeavesExistingOutputIntact preserve_output handled_error)

synconv_cli_test(UnknownTomlKey error_toml handled_error "bitts=8")
synconv_cli_test(RejectEmptyBitDepthAlias error_toml 105 "b=")
synconv_cli_test(RejectEmptyUnknownShortKey error_toml 110 "z=")
synconv_cli_test(UnknownTomlSection error_toml handled_error "[unexpected]\nbits=16")
synconv_cli_test(RejectOnlyConvInToml error_toml handled_error "only-conv=true")
synconv_cli_test(RejectNestedConfigPath error_toml handled_error "config=\"another.toml\"")
synconv_cli_test(RejectOutputPathInToml error_toml handled_error "out=\"result.toml\"")
