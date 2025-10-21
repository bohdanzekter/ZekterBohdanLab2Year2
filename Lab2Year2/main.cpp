//complier MSVC Version 19.44.35217 for x86

#include <iostream>
#include <numeric>
#include <time.h>
#include <random>
#include <vector>
#include <execution>
#include <iomanip>


std::vector<int> initVector(int size)
{
	std::vector<int> v;
	std::mt19937 gen{ std::random_device{}() };
	std::uniform_int_distribution<> dist(0, 1000);
	
	for (int i = 0; i < size; i++)
		v.push_back(dist(gen));
	return v;
}

std::vector<std::vector<int>> initVectors(std::vector<int> sizes)
{
	std::vector<std::vector<int>> vectors (sizes.size());
	for (size_t i = 0; i < sizes.size(); i++)
	{
		vectors[i] = initVector(sizes[i]);
	}
	
	return vectors;
}

double  inclScan(const std::vector<int>& v, auto policy)
{
	std::vector<int> result(v.size());

	auto start = std::chrono::steady_clock::now();
	std::inclusive_scan(policy, v.begin(), v.end(), result.begin());
	auto end = std::chrono::steady_clock::now();

	std::chrono::duration<long double> elapsed_seconds = end - start;
	return elapsed_seconds.count();
}

double inclScan_no_policy(const std::vector<int>& v)
{
    std::vector<int> result(v.size());

    auto start = std::chrono::steady_clock::now();
    std::inclusive_scan(v.begin(), v.end(), result.begin());
    auto end = std::chrono::steady_clock::now();

    std::chrono::duration<double> elapsed_seconds = end - start;
    return elapsed_seconds.count();
}

void checkAllPolicies(const std::vector<std::vector<int>> vectors, const std::vector<int>& SIZES)
{

    std::vector<double> no_policy_results;
    std::vector<double> par_results;
    std::vector<double> par_unseq_results;
    std::vector<double> seq_results;
    std::vector<double> unseq_results;

    for (const auto& vec : vectors)
        no_policy_results.push_back(inclScan_no_policy(vec));
    for (const auto& vec : vectors)
        par_results.push_back(inclScan(vec, std::execution::par));
    for (const auto& vec : vectors)
        par_unseq_results.push_back(inclScan(vec, std::execution::par_unseq));
    for (const auto& vec : vectors)
        seq_results.push_back(inclScan(vec, std::execution::seq));
    for (const auto& vec : vectors)
        unseq_results.push_back(inclScan(vec, std::execution::unseq));

    std::vector<std::string> policy_names = { "no policy","par", "par_unseq", "seq", "unseq" };
    std::vector<std::vector<double>> all_results = { no_policy_results, par_results, par_unseq_results, seq_results, unseq_results };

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

void DivideVector()
{

}


int main() 
{
    const std::vector<int> SIZES = { 20000, 100000, 500000, 1000000, 5000000, 10000000 };
    std::vector<std::vector<int>> vectors = initVectors(SIZES);

    std::vector<int> numbers(100);
    std::iota(numbers.begin(), numbers.end(), 1);

        checkAllPolicies(vectors, SIZES);
        std::cout << std::endl << std::endl;

    return 0;
}
