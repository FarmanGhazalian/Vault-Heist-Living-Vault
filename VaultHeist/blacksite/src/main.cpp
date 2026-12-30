#include <filesystem>
#include "gui/GameEngine.h"
#include "backend/TestSuite.h"
#include "backend/Benchmark.h"
#include <string>

int main(int argc, char* argv[])
{
    auto root = std::filesystem::absolute(argv[0]).parent_path();
    if (std::filesystem::exists(root/"assets")) std::filesystem::current_path(root);
	for (int i = 1; i < argc; i++)
	{
		std::string arg = argv[i];
		if (arg == "--test")
		{
			int p = 0, f = 0;
			bool ok = TestSuite::runAll("test_report.txt", &p, &f);
			return ok ? 0 : 1;
		}
		else if (arg == "--benchmark")
		{
			bool ok = Benchmark::runAll("benchmark_results.csv");
			return ok ? 0 : 1;
		}
	}

	GameEngine engine;
	if (!engine.init())
	{
		return -1;
	}
	engine.run();
	return 0;
}
