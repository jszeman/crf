//! Test build for the C Reactive Framework.
//!
//!   zig build test                 build and run every test suite
//!   zig build test-<suite>         build and run one suite (see `zig build --help`)
//!   zig build test -- -v           extra arguments are passed to the Unity runner
//!   zig build                      only build (and install) the test executables

const std = @import("std");

/// The framework sources every suite links against.
const crf_sources = [_][]const u8{
    "crf/src/chsm.c",
    "crf/src/cpool.c",
    "crf/src/cqueue.c",
    "crf/src/crf.c",
};

const c_flags = [_][]const u8{
    "-Wall",
    "-Wextra",
    "-pedantic",
};

const Suite = struct {
    /// Suite name: the executable is `<name>_test` and the step `test-<name>`.
    name: []const u8,
    /// C sources besides `crf_sources`, relative to the repository root.
    sources: []const []const u8,
    /// Include directories, relative to the repository root, in search order.
    include_dirs: []const []const u8,
    /// Module tests select their signal class enum via `#include SIGNAL_CLASSES_H`.
    signal_classes: bool = true,
    /// Extra compiler flags for this suite's own sources (not the framework).
    extra_flags: []const []const u8 = &.{},
    /// Macros defined for every source in the suite, framework included.
    macros: []const []const u8 = &.{},
    /// Disabled suites keep their `test-<name>` step but are left out of `test`.
    enabled: bool = true,
};

const suites = [_]Suite{
    .{
        .name = "crf",
        .signal_classes = false,
        // chsm_simple_machine.c is generated with `return SIMPLE_SM_SET_STATE(...)`
        // in void functions. GCC only warned about it, clang rejects it by default.
        // Keep it a warning until the code generator template is fixed.
        .extra_flags = &.{"-Wno-error=return-mismatch"},
        // Let the tests simulate interrupts inside queue and pool methods.
        .macros = &.{ "CQUEUE_TEST_HOOKS", "CPOOL_TEST_HOOKS" },
        .sources = &.{
            "test/crf/tsrc/main.c",
            "test/crf/tsrc/cpool_test.c",
            "test/crf/tsrc/cqueue_test.c",
            "test/crf/tsrc/chsm_test.c",
            "test/crf/tsrc/crf_test.c",
            "test/crf/tsrc/chsm_test_functions.c",
            "test/crf/tsrc/chsm_test_machine.c",
            "test/crf/tsrc/chsm_test_machine4.c",
            "test/crf/tsrc/bus_driver.c",
            "test/crf/tsrc/bus_driver_functions.c",
            "test/crf/tsrc/dev_driver.c",
            "test/crf/tsrc/dev_driver_functions.c",
            "test/crf/tsrc/atomic_functions.c",
            "test/crf/tsrc/chsm_simple_machine.c",
            "test/crf/tsrc/chsm_simple_machine_functions.c",
            "test/crf/tsrc/chsm_test_simple.c",
        },
        .include_dirs = &.{ "test/crf/tinc", "crf/inc" },
    },
    .{
        .name = "interfaces",
        .sources = &.{
            "test/modules/interfaces/src/main.c",
            "test/modules/interfaces/src/ut_i2c_driver_mock.c",
            "test/modules/interfaces/src/ut_i2c_driver_mock_test.c",
            "test/modules/interfaces/src/ut_spi_driver_mock.c",
            "test/modules/interfaces/src/ut_spi_driver_mock_test.c",
        },
        .include_dirs = &.{
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "i2c_master",
        .sources = &.{
            "test/modules/i2c_master/src/main.c",
            "test/modules/i2c_master/src/ut_i2c_master_test.c",
            "modules/i2c_master/src/i2c_master.c",
            "modules/i2c_master/src/i2c_master_functions.c",
            "test/modules/interfaces/src/ut_i2c_driver_mock.c",
        },
        .include_dirs = &.{
            "test/modules/i2c_master/inc",
            "modules/i2c_master/inc",
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "spi_master",
        .sources = &.{
            "test/modules/spi_master/src/main.c",
            "test/modules/spi_master/src/ut_spi_master_test.c",
            "modules/spi_master/src/spi_master.c",
            "modules/spi_master/src/spi_master_functions.c",
            "test/modules/interfaces/src/ut_spi_driver_mock.c",
        },
        .include_dirs = &.{
            "test/modules/spi_master/inc",
            "modules/spi_master/inc",
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "fram",
        .sources = &.{
            "test/modules/fram/src/main.c",
            "test/modules/fram/src/ut_fram_test.c",
            "modules/fram/src/fram.c",
            "modules/fram/src/fram_functions.c",
            "modules/i2c_master/src/i2c_master.c",
            "modules/i2c_master/src/i2c_master_functions.c",
            "test/modules/interfaces/src/ut_i2c_driver_mock.c",
        },
        .include_dirs = &.{
            "test/modules/fram/inc",
            "modules/fram/inc",
            "modules/i2c_master/inc",
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "lm73",
        .sources = &.{
            "test/modules/lm73/src/main.c",
            "test/modules/lm73/src/ut_lm73_test.c",
            "modules/lm73/src/lm73.c",
            "modules/lm73/src/lm73_functions.c",
            "modules/i2c_master/src/i2c_master.c",
            "modules/i2c_master/src/i2c_master_functions.c",
            "test/modules/interfaces/src/ut_i2c_driver_mock.c",
        },
        .include_dirs = &.{
            "test/modules/lm73/inc",
            "modules/lm73/inc",
            "modules/i2c_master/inc",
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "ltc2471",
        .sources = &.{
            "test/modules/ltc2471/src/main.c",
            "test/modules/ltc2471/src/ut_ltc2471_test.c",
            "modules/ltc2471/src/ltc2471.c",
            "modules/ltc2471/src/ltc2471_functions.c",
            "modules/interfaces/src/sys_if.c",
            "modules/i2c_master/src/i2c_master.c",
            "modules/i2c_master/src/i2c_master_functions.c",
            "test/modules/interfaces/src/ut_i2c_driver_mock.c",
        },
        .include_dirs = &.{
            "test/modules/ltc2471/inc",
            "modules/ltc2471/inc",
            "modules/i2c_master/inc",
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "dac8565",
        // The generated state machine (modules/dac8565/src/dac8565.c, which defines
        // dac8565_top) was never committed, so this suite does not link yet.
        // Regenerate it from modules/dac8565/doc/dac8565.html, then enable.
        .enabled = false,
        .sources = &.{
            "test/modules/dac8565/src/main.c",
            "test/modules/dac8565/src/dac8565_test.c",
            "modules/dac8565/src/dac8565_functions.c",
            "modules/spi_master/src/spi_master.c",
            "modules/spi_master/src/spi_master_functions.c",
            "test/modules/interfaces/src/ut_spi_driver_mock.c",
        },
        .include_dirs = &.{
            "test/modules/dac8565/inc",
            "modules/dac8565/inc",
            "modules/spi_master/inc",
            "test/modules/interfaces/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
    .{
        .name = "canopen",
        .sources = &.{
            "test/modules/canopen/src/main.c",
            "test/modules/canopen/src/co_nmt_exp_sdo_test.c",
            "test/modules/canopen/src/co_seg_sdo_test.c",
            "test/modules/canopen/src/co_block_sdo_test.c",
            "modules/canopen/src/canopen.c",
            "modules/canopen/src/canopen_functions.c",
            "modules/canopen/src/sdo.c",
            "modules/canopen/src/sdo_functions.c",
            "modules/canopen/src/od.c",
            "modules/canopen/src/sdo_block_dl.c",
            "modules/canopen/src/sdo_block_ul.c",
            "modules/canopen/src/sdo_ul.c",
            "modules/canopen/src/sdo_dl.c",
            "modules/interfaces/src/sys_if.c",
        },
        .include_dirs = &.{
            "test/modules/canopen/inc",
            "modules/canopen/inc",
            "modules/interfaces/inc",
            "crf/inc",
        },
    },
};

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    const unity_dep = b.dependency("unity", .{});
    const unity_include_dirs = [_]std.Build.LazyPath{
        unity_dep.path("src"),
        unity_dep.path("extras/fixture/src"),
        unity_dep.path("extras/memory/src"),
    };

    const unity_mod = b.createModule(.{
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });
    unity_mod.addCSourceFiles(.{
        .root = unity_dep.path("."),
        .files = &.{
            "src/unity.c",
            "extras/fixture/src/unity_fixture.c",
            "extras/memory/src/unity_memory.c",
        },
    });
    for (unity_include_dirs) |dir| unity_mod.addIncludePath(dir);
    const unity = b.addLibrary(.{
        .name = "unity",
        .linkage = .static,
        .root_module = unity_mod,
    });

    const test_all = b.step("test", "Build and run all test suites");

    for (suites) |suite| {
        const mod = b.createModule(.{
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        });
        const flags = std.mem.concat(b.allocator, []const u8, &.{ &c_flags, suite.extra_flags }) catch @panic("OOM");
        mod.addCSourceFiles(.{ .files = suite.sources, .flags = flags });
        mod.addCSourceFiles(.{ .files = &crf_sources, .flags = &c_flags });
        for (suite.include_dirs) |dir| mod.addIncludePath(b.path(dir));
        for (unity_include_dirs) |dir| mod.addIncludePath(dir);
        mod.addCMacro("NDEBUG", "1");
        for (suite.macros) |name| mod.addCMacro(name, "1");
        if (suite.signal_classes) mod.addCMacro("SIGNAL_CLASSES_H", "\"signal_classes.h\"");
        mod.linkLibrary(unity);

        const exe = b.addExecutable(.{
            .name = b.fmt("{s}_test", .{suite.name}),
            .root_module = mod,
        });
        if (suite.enabled) b.installArtifact(exe);

        const run = b.addRunArtifact(exe);
        if (b.args) |args| run.addArgs(args);

        const step = b.step(
            b.fmt("test-{s}", .{suite.name}),
            b.fmt("Build and run the {s} tests", .{suite.name}),
        );
        step.dependOn(&run.step);
        if (suite.enabled) test_all.dependOn(&run.step);
    }
}
