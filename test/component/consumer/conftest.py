"""The steps of the consumer's scenarios: this repository's own build (build/debug, or the folder the environment word
VIGINEUNITTEST_BUILD_DIR names) is installed into a folder of the scenario, and the consumer in program/ is configured,
built and run against that install alone, with the compiler and the build type of the own build. Every wait has a limit."""
import os
import pathlib
import re
import shutil
import subprocess

import pytest
from pytest_bdd import given, parsers, then, when
from vigine_teststeps import network
from vigine_teststeps.install_steps import install_the_build

pytest_plugins = ["vigine_teststeps.tags", "helpersteps"]

PROGRAM = pathlib.Path(__file__).resolve().parent / "program"
REPOSITORY = pathlib.Path(__file__).resolve().parents[3]
WAIT = 900


def build_folder():
    named = os.environ.get("VIGINEUNITTEST_BUILD_DIR")
    found = pathlib.Path(named) if named else REPOSITORY / "build" / "debug"
    assert (found / "CMakeCache.txt").is_file(), f"VigineUnitTest is not configured: no {found / 'CMakeCache.txt'}"
    return found


def cache_value(name):
    for line in (build_folder() / "CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        found = re.match(rf"{re.escape(name)}(:[A-Z]+)?=(.*)$", line)
        if found:
            return found.group(2)
    pytest.fail(f"the CMakeCache.txt of the build has no {name}")


def toolchain_word():
    """The toolchain file of the own build, when it names one: it brings the linker and the tools beside the compiler."""
    text = (build_folder() / "CMakeCache.txt").read_text(encoding="utf-8")
    found = re.search(r"^CMAKE_TOOLCHAIN_FILE(:[A-Z]+)?=(.+)$", text, re.MULTILINE)
    return [f"-DCMAKE_TOOLCHAIN_FILE={found.group(2)}"] if found else []


def run(arguments, cwd=None, **words):
    done = subprocess.run([str(word) for word in arguments], cwd=cwd, capture_output=True, text=True, timeout=WAIT,
                          check=False, env=network.environment_beside(**words))
    return done.returncode, done.stdout + done.stderr


def must(arguments, what):
    code, output = run(arguments)
    assert code == 0, f"{what} ended with {code}:\n" + "\n".join(output.splitlines()[-30:])
    return output


@pytest.fixture
def world():
    return {}


@given("the consumer is built against an install of this build")
def consumer_is_built(world, tmp_path):
    build_the_consumer(world, tmp_path, [])


@given(parsers.parse("the consumer with a program that lists its cases for {seconds:d} seconds is built against an "
                     "install of this build"))
def slow_consumer_is_built(world, tmp_path, seconds):
    build_the_consumer(world, tmp_path, [f"-DCONSUMER_LISTING_SECONDS={seconds}"])


# A step of the scenario's own, not a Given: the build with the sanitizer is what the scenario is about, and a known
# defect of that build shows there.
@when(parsers.parse('the consumer is built with the sanitizer "{sanitizer}" against an install of this build'))
def sanitized_consumer_is_built(world, tmp_path, sanitizer):
    build_the_consumer(world, tmp_path, [f"-DVIGINE_SANITIZER={sanitizer}"])


@pytest.fixture(scope="session", name="build_the_consumer")
def the_way_to_build_it():
    return build_the_consumer


@pytest.fixture(scope="session")
def ctest_of_the_build():
    return lambda build, words: run([cache_value("CMAKE_CTEST_COMMAND"), "--test-dir", build, *words])


def build_the_consumer(world, tmp_path, settings):
    prefix = tmp_path / "installed"
    done = install_the_build(build_folder(), prefix)
    assert done.returncode == 0, f"installing this build failed:\n{(done.stdout + done.stderr)[-3000:]}"
    build = tmp_path / "consumer-build"
    must([cache_value("CMAKE_COMMAND"), "-S", PROGRAM, "-B", build, "-G", "Ninja", f"-DCMAKE_BUILD_TYPE={cache_value('CMAKE_BUILD_TYPE')}",
          f"-DCMAKE_CXX_COMPILER={cache_value('CMAKE_CXX_COMPILER')}", f"-DCMAKE_PREFIX_PATH={prefix}", *toolchain_word(), *settings],
         "configuring the consumer")
    must([cache_value("CMAKE_COMMAND"), "--build", build], "building the consumer")
    world["build"] = build


@when("ctest runs the consumer's tests")
def ctest_runs(world):
    world["listing"] = must([cache_value("CMAKE_CTEST_COMMAND"), "--test-dir", world["build"], "-N"], "listing the consumer's tests")
    world["code"], world["output"] = run([cache_value("CMAKE_CTEST_COMMAND"), "--test-dir", world["build"], "--output-on-failure"])


@then(parsers.re(r"ctest names (?P<names>.+)"))
def ctest_names(world, names):
    for name in re.findall(r'"([^"]+)"', names):
        assert name in world["listing"], f"ctest does not list {name}:\n{world['listing']}"


@then("every test ctest ran has passed")
def every_test_passed(world):
    assert world["code"] == 0, world["output"]


@then("the XML results lie in the consumer's build folder")
def xml_results_lie_there(world):
    folder = world["build"] / "test-results"
    assert list(folder.rglob("*.xml")), f"no XML results in {folder}"


@then(parsers.parse("ctest gives every program of the consumer {seconds:d} seconds to list its cases"))
def listing_has_its_time(world, seconds):
    given_times = {file.name: re.findall(r"TEST_DISCOVERY_TIMEOUT\s+\[==\[(\d+)\]==\]", file.read_text(encoding="utf-8"))
                   for file in world["build"].glob("*_include.cmake")}
    assert given_times, f"no listing of a test program in {world['build']}"
    assert all(set(times) == {str(seconds)} for times in given_times.values()), given_times


def failing_program(world):
    found = shutil.which("consumer_failing", path=str(world["build"])) or shutil.which(
        "consumer_failing.exe", path=str(world["build"]))
    assert found, f"no program consumer_failing in {world['build']}"
    return found


@when("the failing program of the consumer is run")
def failing_program_is_run(world):
    world["code"], world["output"] = run([failing_program(world)])


@when("the failing program of the consumer is asked for the options of the address sanitizer")
def sanitizer_is_asked(world):
    world["code"], world["output"] = run([failing_program(world)], ASAN_OPTIONS="help=1")


@then("the address sanitizer of the program lists them")
def sanitizer_lists_its_options(world):
    assert "Available flags for AddressSanitizer" in world["output"], f"the program carries none:\n{world['output']}"


@then(parsers.parse('it ends with a failure and names "{name}"'))
def ends_with_a_failure(world, name):
    assert world["code"] != 0, f"the failing case passed:\n{world['output']}"
    assert name in world["output"], f"the failure does not name {name}:\n{world['output']}"
