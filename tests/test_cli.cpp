#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

#include "test_support.h"

namespace fs = std::filesystem;
using Arguments = std::vector<std::string>;

static std::string ReadFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    EXPECT_TRUE(file.is_open()) << path;
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

class Cli : public testing::Test {
protected:
    fs::path original;
    fs::path work;

    void SetUp() override {
        original = fs::current_path();
        std::string pattern = (original / "diff-test-XXXXXX").string();
        ASSERT_NE(nullptr, mkdtemp(pattern.data()));
        work = pattern;
        fs::current_path(work);
    }

    void TearDown() override {
        fs::current_path(original);
        if (!work.empty()) fs::remove_all(work);
    }

    void Run(const Arguments& args, int status, const std::string& output = "",
             const std::string& input = "", bool broken_pipe = false) {
        SCOPED_TRACE(testing::PrintToString(args));
        ASSERT_TRUE(std::ofstream("stdin") << input);

        std::vector<char*> argv = {const_cast<char*>(DIFF_EXECUTABLE)};
        for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
        argv.push_back(nullptr);

        // Flush the test runner output before the child redirects its streams.
        ASSERT_EQ(0, std::fflush(nullptr));
        pid_t child = fork();
        ASSERT_GE(child, 0);
        if (child == 0) {
            if (!freopen("stdin", "r", stdin) || !freopen("stderr", "w", stderr)) _exit(126);
            if (broken_pipe) {
                int ends[2];
                if (pipe(ends) < 0 || dup2(ends[1], STDOUT_FILENO) < 0) _exit(126);
                close(ends[0]);
                close(ends[1]);
            } else if (!freopen("stdout", "w", stdout)) {
                _exit(126);
            }

            execv(argv[0], argv.data());
            _exit(127);
        }

        int result = 0;
        pid_t waited;
        do {
            waited = waitpid(child, &result, 0);
        } while (waited < 0 && errno == EINTR);

        ASSERT_EQ(child, waited);
        ASSERT_TRUE(WIFEXITED(result)) << result;
        std::string error = ReadFile("stderr");
        EXPECT_EQ(status, WEXITSTATUS(result)) << error;
        EXPECT_EQ(status == 0, error.empty()) << error;

        if (broken_pipe) return;
        if (args == Arguments{"-h"} || args == Arguments{"--help"}) {
            EXPECT_NE(std::string::npos, ReadFile("stdout").find("Usage:"));
        } else {
            EXPECT_EQ(output, ReadFile("stdout"));
        }
    }
};

TEST_F(Cli, HandlesStreamsAndOptionForms) {
    Run({}, 0, "(2*x)\n", "x^2\n");
    Run({"--var", "x"}, 0, "y\n", "x*y");
    Run({"--expr", "-x"}, 0, "(-1)\n");
    Run({"--expr=x*y", "--var=x"}, 0, "y\n");
    Run({"-lvx", "-ex^2"}, 0, "2 \\cdot x\n");
    Run({"--expr=--x"}, 0, "1\n");
    Run({"-e", "x*y", "-v", "x", "-l"}, 0, "y\n");
    Run({"-e", "x*y", "--var", "x"}, 0, "y\n");
    Run({"--latex", "-e", "\\sqrt{x}"}, 0, "\\frac{1}{2 \\cdot \\sqrt{x}}\n");
    Run({"-h"}, 0);
    Run({"--help"}, 0);
}

TEST_F(Cli, ReadsAndReplacesFiles) {
    const std::string source = "input file";
    const std::string target = "output file";
    ASSERT_TRUE(std::ofstream(source) << "x^2\n");

    Run({"--input", DIFF_EXAMPLES "/in.txt"}, 0, "((3*(x^2))+cos(x))\n");
    Run({"--input=" + source, "--output=" + target}, 0);
    EXPECT_EQ("(2*x)\n", ReadFile(target));
    Run({"-i", source, "-o", target, "-l"}, 0);
    EXPECT_EQ("2 \\cdot x\n", ReadFile(target));
    Run({"--input", source}, 0, "(2*x)\n");
    Run({"--output", target, "--input", source}, 0);
    EXPECT_EQ("(2*x)\n", ReadFile(target));
    Run({"--output", target, "--latex"}, 0, "", "sqrt(x)");
    EXPECT_EQ("\\frac{1}{2 \\cdot \\sqrt{x}}\n", ReadFile(target));
    Run({"--expr", "x", "--output", target}, 0);
    EXPECT_EQ("1\n", ReadFile(target));

    Run({"--expr", "x+", "--output", target}, 1);
    Run({"--input", "missing", "--output", target}, 1);
    EXPECT_EQ("1\n", ReadFile(target));

    Run({"--input", source, "--output", source}, 0);
    EXPECT_EQ("(2*x)\n", ReadFile(source));
    fs::create_symlink(target, "link");
    Run({"--output", "link"}, 0, "", "42");
    EXPECT_TRUE(fs::is_symlink("link"));
    EXPECT_EQ("0\n", ReadFile(target));

    for (const auto& file : fs::directory_iterator(work)) {
        EXPECT_NE(0u, file.path().filename().string().find(".diff-"));
    }
}

TEST_F(Cli, RejectsInvalidOptions) {
    const Arguments cases[] = {
        {"--inp", "in"}, {"--exp=x"}, {"--latex=1"}, {"--unknown"},
        {"--expr=x", "-ex"}, {"-ll"}, {"--output="}, {"--input="},
        {"-lh"}, {"-h", "-e", "x"}, {"--", "extra"}, {"-e", "x", "extra"},
        {"--input", "in", "--expr", "x"}, {"-e", "x", "--input", "in"},
        {"--input"}, {"--output"}, {"--expr"}, {"--input", "--latex"},
        {"--expr", "x", "-e", "x"}, {"--input", "in", "--input", "in"},
        {"--output", "out", "--output", "in"}, {"in"},
        {"-d"}, {"--dump"}, {"-d", "0", "--dump", "1"},
        {"-i", "in", "--expr", "x"}, {"-o", "-v", "x"},
        {"-l", "--latex"}, {"--var", "x", "-v", "y"}, {"--expr", "--dump", "0"}
    };

    for (const auto& args : cases) Run(args, 2);
    for (const char* number : {"", "-1", "4", "2x", "1.5", "999999999999999999999999"}) {
        Run({"-e", "x", "-d", number}, 2);
    }
}

TEST_F(Cli, ChecksInputSizeAndEmbeddedNul) {
    const size_t limit = 64 * 1024;
    Run({}, 1);
    Run({}, 1, "", std::string("x\0y", 3));
    Run({}, 0, "1\n", "x" + std::string(limit - 1, ' '));
    Run({}, 1, "", "x" + std::string(limit, ' '));
}

TEST_F(Cli, ReportsWriteFailures) {
    Run({"--output", "."}, 1, "", "x");
    Run({"--output", "missing/file"}, 1, "", "x");
    if (fs::is_character_file("/dev/full")) Run({"--output", "/dev/full"}, 1, "", "x");
    Run({"--expr", "x"}, 1, "", "", true);
}

TEST_F(Cli, ApiDefaultsDoNotWriteDumps) {
    Result text(DiffExpression("x*x", "x"));
    Result latex(DiffExpressionWithFormat("x*x", "x", DIFF_FORMAT_LATEX));
    EXPECT_STREQ("(2*x)", text.get());
    EXPECT_STREQ("2 \\cdot x", latex.get());
    EXPECT_TRUE(fs::is_empty(work));
}

class Dumps : public Cli, public testing::WithParamInterface<int> {};

TEST_P(Dumps, WritesOnlySelectedStagesInDebug) {
    int mode = GetParam();
    Arguments args = {"-e", "x*x"};
    if (mode >= 0) {
        args.push_back(mode % 2 ? "-d" : "--dump");
        args.push_back(std::to_string(mode));
    }
    Run(args, 0, "(2*x)\n");

    int stage = 0;
    for (const char* file : {"original.dot", "differentiated.dot", "optimized.dot"}) {
        ++stage;
        if (EXPECT_DUMPS && (mode == 0 || mode == stage)) {
            EXPECT_EQ(0u, ReadFile(file).find("digraph Tree")) << file;
        } else {
            EXPECT_FALSE(fs::exists(file)) << file;
        }
    }
}

INSTANTIATE_TEST_SUITE_P(Debug, Dumps, testing::Range(-1, 4));
