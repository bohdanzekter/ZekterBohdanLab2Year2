//complier MSVC Version 19.44.35217 for x86

#include <iostream>
#include <numeric>
#include <time.h>
#include <random>
#include <vector>
#include <execution>
#include <iomanip>
#include <format>
#include <limits>

#include <windows.h>

std::vector<int> initVector(int size);
std::vector<std::vector<int>> initVectors(std::vector<int> sizes);
double  inclScan(const std::vector<int>& v, auto policy);
double inclScanNoPolicy(const std::vector<int>& v);
void checkAllPolicies(const std::vector<std::vector<int>> vectors, const std::vector<int>& SIZES, int K);

double myParallelInclusiveScan(int K, const std::vector<int>& v);
void analyzePerformance(const std::vector<int>& vec);
double averageTimeForK(int K, std::vector<int> vec);

int main()
{

	const std::vector<int> SIZES = { 10000, 100000, 500000, 1000000, 5000000, 10000000, 1000000000 };
	std::vector<std::vector<int>> vectors = initVectors(SIZES);

	int K = 2;
	checkAllPolicies(vectors, SIZES, K);
	std::cout << std::endl << std::endl;

	unsigned int num_threads = std::thread::hardware_concurrency();
	std::cout << "Hardware threads: " << num_threads << std::endl;

	for (auto vec = vectors.begin()+5; vec != vectors.end()-1; vec++)
	{
		analyzePerformance(*vec);
	}
	
	return 0;
}

void analyzePerformance(const std::vector<int>& vec)
{
	const int K_width = 15;
	const int time_width = 15;
	const int NUM_THREADS = 20;

	double min_time = (std::numeric_limits<double>::max)();
	int best_K = 0;

	std::cout << "Vectors size: " << (vec).size() << std::endl;

	std::cout << std::left << std::setw(K_width) << "K"
		<< std::setw(time_width) << "Time" << std::endl;

	std::cout << std::fixed << std::setprecision(8);
	for (size_t K = 1; K <= NUM_THREADS; K++)
	{
		double average_time = averageTimeForK(K, vec);

		std::cout << std::left << std::setw(K_width) << K
			<< std::setw(time_width) << average_time << std::endl;

		if (average_time < min_time)
		{
			min_time = average_time;
			best_K = K;
		}
	}

	unsigned int hardware_threads = std::thread::hardware_concurrency();

	std::cout << "\n\n--- Analysis of results ---\n";

	std::cout << "Fastest for K = " << best_K << std::endl;
	std::cout << "Minimal time: " << min_time << " sec" << std::endl;
}

double averageTimeForK(int K, std::vector<int> vec)
{
	const int NUM_RUNS = 10;
	double total_time = 0.0;

	for (int run = 0; run < NUM_RUNS; ++run) {
		total_time += myParallelInclusiveScan(K, vec);
	}

	return total_time / NUM_RUNS;
}

std::vector<int> initVector(int const SIZE)
{
	std::vector<int> v;
	std::mt19937 gen{ std::random_device{}() };
	std::uniform_int_distribution<> dist(0, 1000);

	for (int i = 0; i < SIZE; i++)
		v.push_back(dist(gen));
	return v;
}

std::vector<std::vector<int>> initVectors(std::vector<int> SIZES)
{
	std::vector<std::vector<int>> vectors(SIZES.size());
	for (size_t i = 0; i < SIZES.size(); i++)
	{
		vectors[i] = initVector(SIZES[i]);
	}

	return vectors;
}

double  inclScan(const std::vector<int>& v, auto policy)
{
	std::vector<int> result(v.size());

	auto start = std::chrono::steady_clock::now();
	std::inclusive_scan(policy, v.begin(), v.end(), result.begin(), std::multiplies<>());
	auto end = std::chrono::steady_clock::now();

	std::chrono::duration<long double> elapsed_seconds = end - start;
	return elapsed_seconds.count();
}

double inclScanNoPolicy(const std::vector<int>& v)
{
	std::vector<int> result(v.size());

	auto start = std::chrono::steady_clock::now();
	std::inclusive_scan(v.begin(), v.end(), result.begin());
	auto end = std::chrono::steady_clock::now();

	std::chrono::duration<double> elapsed_seconds = end - start;
	return elapsed_seconds.count();
}

double myParallelInclusiveScan(int K, const std::vector<int>& v) {

	auto start = std::chrono::steady_clock::now();


	std::vector<int> result(v.size());
	std::vector<long long> block_sums(K);
	size_t blockSize = v.size() / K;


	{
		std::vector<std::thread> threads;
		for (int i = 0; i < K; ++i) {
			auto start_it = v.begin() + (i * blockSize);
			auto end_it = (i == K - 1) ? v.end() : v.begin() + ((i + 1) * blockSize);
			auto result_start_it = result.begin() + i * blockSize;

			threads.emplace_back([=, &block_sums]() {
				std::inclusive_scan(std::execution::seq, start_it, end_it, result_start_it);

				size_t currentBlockSize = std::distance(start_it, end_it);
				if (currentBlockSize > 0) {
					block_sums[i] = *(result_start_it + currentBlockSize - 1);
				}
				});
		}

		for (auto& t : threads) {
			t.join();
		}
	}
	std::vector<long long> offsets(K, 0);

	std::inclusive_scan(std::execution::seq, block_sums.begin(), block_sums.end() - 1, offsets.begin() + 1);

	auto end = std::chrono::steady_clock::now();

	std::chrono::duration<double> elapsed_seconds = end - start;
	return elapsed_seconds.count();
}

void checkAllPolicies(const std::vector<std::vector<int>> vectors, const std::vector<int>& SIZES, int K)
{

	std::vector<double> no_policy_results;
	std::vector<double> par_results;
	std::vector<double> par_unseq_results;
	std::vector<double> seq_results;
	std::vector<double> unseq_results;
	std::vector<double> my_result;

	for (const auto& vec : vectors)
		no_policy_results.push_back(inclScanNoPolicy(vec));
	for (const auto& vec : vectors)
		par_results.push_back(inclScan(vec, std::execution::par));
	for (const auto& vec : vectors)
		par_unseq_results.push_back(inclScan(vec, std::execution::par_unseq));
	for (const auto& vec : vectors)
		seq_results.push_back(inclScan(vec, std::execution::seq));
	for (const auto& vec : vectors)
		unseq_results.push_back(inclScan(vec, std::execution::unseq));
	for (int i = 0; i < SIZES.size(); i++)
		my_result.push_back(myParallelInclusiveScan(K, vectors[i]));


	std::string my = std::format("my K:({})", K);

	std::vector<std::string> policy_names = { "no policy","par", "par_unseq", "seq", "unseq", my };
	std::vector<std::vector<double>> all_results = { no_policy_results, par_results, par_unseq_results, seq_results, unseq_results ,my_result };

	const int policy_width = 15;
	const int time_width = 15;

	std::cout << std::left << std::setw(policy_width) << "Policy";
	for (int size : SIZES) {
		std::cout << std::setw(time_width) << size;
	}
	std::cout << std::endl;

	std::cout << std::setfill('-') << std::setw(policy_width + time_width * SIZES.size()) << "" << std::endl;
	std::cout << std::setfill(' ');

	std::cout << std::fixed << std::setprecision(8);

	for (size_t i = 0; i < policy_names.size(); ++i) {
		std::cout << std::left << std::setw(policy_width) << policy_names[i];
		for (double result : all_results[i]) {
			std::cout << std::setw(time_width) << result;
		}
		std::cout << std::endl;
	}
}
