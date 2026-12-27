#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <map>
#include <ostream>
#include <random>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace Titan::AI::NEAT
{
using Values = std::vector<double>;

// These identifiers are also stored in version 2 model files.
enum class Activation : unsigned
{
    Tanh = 0,
    Sigmoid = 1,
    ReLU = 2,
    Linear = 3
};

struct Activations
{
    Activation hidden = Activation::Tanh;
    Activation output = Activation::Tanh;

    void validate() const
    {
        if (hidden > Activation::Linear || output > Activation::Linear)
        {
            throw std::invalid_argument("Unknown activation function");
        }
    }
};

struct Gene
{
    unsigned innovation;
    unsigned from;
    unsigned to;
    double weight;
    bool enabled = true;
};

// Population keeps genes in innovation order so parents can be aligned.
using Genome = std::vector<Gene>;

class Network
{
public:
    Network(unsigned inputs, unsigned outputs, const Genome& genome,
            Activations functions = {})
        : inputCount(inputs), outputCount(outputs), nodeCount(inputs + 1 + outputs),
          activations(functions)
    {
        activations.validate();
        validateSize(genome);
        buildConnections(genome);
        sortForEvaluation();
    }

    unsigned inputs() const
    {
        return inputCount;
    }

    unsigned outputs() const
    {
        return outputCount;
    }

    unsigned hidden() const
    {
        const unsigned biasCount = 1;
        const unsigned hiddenCount = nodeCount - inputCount - outputCount - biasCount;
        return hiddenCount;
    }

    std::size_t connections() const
    {
        const std::size_t connectionCount = edges.size();
        return connectionCount;
    }

    Values operator()(std::span<const double> input) const
    {
        Values state(nodeCount, 0.0);
        setInputs(input, state);

        // Incoming connections for each node are adjacent in evaluation order.
        auto edge = edges.begin();
        for (unsigned node : evaluationOrder)
        {
            if (node <= inputCount)
            {
                continue;
            }

            double weightedSum = 0.0;
            while (edge != edges.end() && edge->to == node)
            {
                weightedSum += state[edge->from] * edge->weight;
                ++edge;
            }

            if (!std::isfinite(weightedSum))
            {
                throw std::overflow_error("Non-finite activation");
            }

            Activation function = activations.hidden;
            if (node <= inputCount + outputCount)
            {
                function = activations.output;
            }

            state[node] = activate(weightedSum, function);
        }

        const auto firstOutput = state.begin() + inputCount + 1;
        Values output(firstOutput, firstOutput + outputCount);
        return output;
    }

    // Save the inference graph. The schema identifies feature and output order.
    void save(std::ostream& out, const std::string& schema) const
    {
        out.imbue(std::locale::classic());
        // Keep the original wire format whenever both layers use tanh.
        const bool defaultHidden = activations.hidden == Activation::Tanh;
        const bool defaultOutput = activations.output == Activation::Tanh;
        const bool legacyFormat = defaultHidden && defaultOutput;
        out << std::dec << std::defaultfloat << std::setprecision(17);

        if (legacyFormat)
        {
            out << "TITAN_NEAT_1 ";
        }
        else
        {
            out << "TITAN_NEAT_2 ";
        }

        out << std::quoted(schema) << ' ' << inputCount << ' '
            << outputCount << ' ' << edges.size();

        if (!legacyFormat)
        {
            out << ' ' << static_cast<unsigned>(activations.hidden)
                << ' ' << static_cast<unsigned>(activations.output);
        }

        out << '\n';

        for (const Edge& edge : edges)
        {
            out << edge.from << ' ' << edge.to << ' ' << edge.weight << '\n';
        }

        if (!out)
        {
            throw std::runtime_error("Model write failed");
        }
    }

    static Network load(std::istream& in, const std::string& expected)
    {
        in.imbue(std::locale::classic());
        std::string version;
        std::string schema;
        unsigned inputs = 0;
        unsigned outputs = 0;
        unsigned count = 0;

        in >> std::dec >> version >> std::quoted(schema) >> inputs >> outputs >> count;
        const bool knownVersion = version == "TITAN_NEAT_1" || version == "TITAN_NEAT_2";
        if (!in || !knownVersion || schema != expected || count > maxConnections)
        {
            throw std::runtime_error("Missing or incompatible NEAT model");
        }

        Activations functions;
        if (version == "TITAN_NEAT_2")
        {
            unsigned hiddenId = 0;
            unsigned outputId = 0;
            in >> hiddenId >> outputId;
            if (!in)
            {
                throw std::runtime_error("Missing activation settings");
            }

            functions.hidden = static_cast<Activation>(hiddenId);
            functions.output = static_cast<Activation>(outputId);
            functions.validate();
        }

        Genome genes;
        for (unsigned index = 0; index < count; ++index)
        {
            Gene gene{index, 0, 0, 0.0};
            in >> gene.from >> gene.to >> gene.weight;
            if (!in)
            {
                throw std::runtime_error("Bad model edge");
            }

            genes.push_back(gene);
        }

        std::string trailingData;
        if (in >> trailingData)
        {
            throw std::runtime_error("Trailing model data");
        }

        Network network(inputs, outputs, genes, functions);
        return network;
    }

private:
    struct Edge
    {
        unsigned from;
        unsigned to;
        double weight;
    };

    static constexpr unsigned maxConnections = 1000000;
    unsigned inputCount;
    unsigned outputCount;
    unsigned nodeCount;
    Activations activations;
    std::vector<Edge> edges;
    std::vector<unsigned> evaluationOrder;

    static double activate(double value, Activation function)
    {
        double result = value;
        switch (function)
        {
            case Activation::Tanh:
                result = std::tanh(value);
                break;

            case Activation::Sigmoid:
                // Keep the exponent non-positive even for very negative inputs.
                if (value >= 0.0)
                {
                    result = 1.0 / (1.0 + std::exp(-value));
                }
                else
                {
                    const double exponent = std::exp(value);
                    result = exponent / (1.0 + exponent);
                }
                break;

            case Activation::ReLU:
                result = (std::max)(0.0, value);
                break;

            case Activation::Linear:
                break;
        }

        return result;
    }

    void validateSize(const Genome& genome) const
    {
        const bool invalidInputs = inputCount == 0 || inputCount > 65536;
        const bool invalidOutputs = outputCount == 0 || outputCount > 65536;
        if (invalidInputs || invalidOutputs || genome.size() > maxConnections)
        {
            throw std::invalid_argument("Invalid network size");
        }
    }

    void setInputs(std::span<const double> input, Values& state) const
    {
        if (input.size() != inputCount)
        {
            throw std::invalid_argument("Incorrect input count");
        }

        for (unsigned index = 0; index < inputCount; ++index)
        {
            if (!std::isfinite(input[index]))
            {
                throw std::invalid_argument("Non-finite input");
            }

            state[index] = input[index];
        }

        state[inputCount] = 1.0; // Bias
    }

    // Hidden node IDs are shared across lineages and may have gaps.
    // Map only the IDs used by this network to contiguous state indices.
    unsigned localIndex(unsigned id, std::map<unsigned, unsigned>& hiddenIndices)
    {
        const unsigned firstHidden = inputCount + 1 + outputCount;
        if (id < firstHidden)
        {
            return id;
        }

        auto [entry, added] = hiddenIndices.try_emplace(id, nodeCount);
        if (added)
        {
            ++nodeCount;
        }

        const unsigned index = entry->second;
        return index;
    }

    void buildConnections(const Genome& genome)
    {
        std::map<unsigned, unsigned> hiddenIndices;
        std::set<std::pair<unsigned, unsigned>> seen;

        for (const Gene& gene : genome)
        {
            if (!gene.enabled)
            {
                continue;
            }

            const bool fromOutput = gene.from > inputCount && gene.from <= inputCount + outputCount;
            const bool toInputOrBias = gene.to <= inputCount;
            const bool duplicate = !seen.emplace(gene.from, gene.to).second;
            if (fromOutput || toInputOrBias || duplicate || !std::isfinite(gene.weight))
            {
                throw std::invalid_argument("Invalid connection");
            }

            const unsigned source = localIndex(gene.from, hiddenIndices);
            const unsigned destination = localIndex(gene.to, hiddenIndices);
            edges.push_back({source, destination, gene.weight});
        }
    }

    void sortForEvaluation()
    {
        std::vector<std::vector<unsigned>> children(nodeCount);
        std::vector<unsigned> incoming(nodeCount, 0);
        std::vector<unsigned> rank(nodeCount, 0);
        for (const Edge& edge : edges)
        {
            children[edge.from].push_back(edge.to);
            ++incoming[edge.to];
        }

        // Kahn's algorithm. Queue a node once all its inputs are ready.
        for (unsigned node = 0; node < nodeCount; ++node)
        {
            if (incoming[node] == 0)
            {
                evaluationOrder.push_back(node);
            }
        }

        for (unsigned index = 0; index < evaluationOrder.size(); ++index)
        {
            const unsigned node = evaluationOrder[index];
            rank[node] = index;
            for (unsigned child : children[node])
            {
                --incoming[child];
                if (incoming[child] == 0)
                {
                    evaluationOrder.push_back(child);
                }
            }
        }

        if (evaluationOrder.size() != nodeCount)
        {
            throw std::invalid_argument("Cycle in feed-forward network");
        }

        auto earlierDestination = [&rank](const Edge& left, const Edge& right)
        {
            const bool earlier = rank[left.to] < rank[right.to];
            return earlier;
        };

        std::stable_sort(edges.begin(), edges.end(), earlierDestination);
    }
};

struct Config
{
    unsigned inputs = 0;
    unsigned outputs = 0;
    unsigned population = 160;
    unsigned seed = 42;
    double split_rate = 0.08;
    double link_rate = 0.20;
    double crossover_rate = 0.70;
    unsigned target_species = 8;
    Activations activations{};
};

struct Stats
{
    unsigned generation;
    std::size_t species;
    double fitness;
};

class Population
{
public:
    explicit Population(Config options)
        : config(options), rng(config.seed), nextNode(config.inputs + config.outputs + 1)
    {
        validateConfig();
        pool.resize(config.population);

        // Start with direct links from every input and the bias to every output.
        for (Member& member : pool)
        {
            for (unsigned source = 0; source <= config.inputs; ++source)
            {
                for (unsigned output = 1; output <= config.outputs; ++output)
                {
                    const unsigned destination = config.inputs + output;
                    Gene gene = makeLink(source, destination, randomWeight());
                    member.genes.push_back(gene);
                }
            }
        }
    }

    // The callback scores one candidate. Higher scores win.
    template<class Fitness>
    Stats step(Fitness&& fitness)
    {
        for (Member& member : pool)
        {
            const Network candidate(config.inputs, config.outputs, member.genes, config.activations);
            member.score = fitness(candidate);
            if (!std::isfinite(member.score))
            {
                throw std::invalid_argument("Non-finite fitness");
            }

            if (member.score > best.score)
            {
                best = member;
            }
        }

        classify();
        ++generation;
        Stats stats{generation, groups.size(), best.score};
        breed();
        return stats;
    }

    Network champion() const
    {
        if (generation == 0)
        {
            throw std::logic_error("Evaluate a generation first");
        }

        Network championNetwork(config.inputs, config.outputs, best.genes, config.activations);
        return championNetwork;
    }

private:
    struct Member
    {
        Genome genes;
        double score = 0;
    };

    struct Species
    {
        Genome representative;
        std::vector<unsigned> members;
    };

    Config config;
    std::mt19937 rng;
    std::map<std::pair<unsigned, unsigned>, unsigned> innovations;
    std::map<unsigned, unsigned> splits;
    unsigned nextNode;
    unsigned generation = 0;
    std::vector<Member> pool;
    std::vector<Species> groups;
    double threshold = 1.5;
    Member best{{}, -std::numeric_limits<double>::infinity()};

    void validateConfig() const
    {
        config.activations.validate();
        const bool invalidInputs = config.inputs == 0 || config.inputs > 65536;
        const bool invalidOutputs = config.outputs == 0 || config.outputs > 65536;
        const auto connections = (std::uint64_t(config.inputs) + 1) * config.outputs;
        const bool invalidPopulation = config.population < 2 || config.target_species == 0;
        if (invalidInputs || invalidOutputs || connections > 1000000 || invalidPopulation)
        {
            throw std::invalid_argument("Invalid NEAT configuration");
        }

        for (double rate : {config.split_rate, config.link_rate, config.crossover_rate})
        {
            if (!std::isfinite(rate) || rate < 0.0 || rate > 1.0)
            {
                throw std::invalid_argument("Invalid probability");
            }
        }
    }

    double random()
    {
        const double value = std::generate_canonical<double, 53>(rng);
        return value;
    }

    unsigned pick(unsigned count)
    {
        std::uniform_int_distribution<unsigned> distribution(0, count - 1);
        const unsigned index = distribution(rng);
        return index;
    }

    double randomWeight()
    {
        const double weight = 4.0 * random() - 2.0;
        return weight;
    }

    Gene makeLink(unsigned source, unsigned destination, double weight)
    {
        const auto endpoints = std::make_pair(source, destination);
        const unsigned nextInnovation = static_cast<unsigned>(innovations.size());
        auto entry = innovations.try_emplace(endpoints, nextInnovation).first;
        Gene connection{entry->second, source, destination, weight};
        return connection;
    }

    static bool older(const Gene& left, const Gene& right)
    {
        const bool earlier = left.innovation < right.innovation;
        return earlier;
    }

    static double distance(const Genome& left, const Genome& right)
    {
        std::size_t leftIndex = 0;
        std::size_t rightIndex = 0;
        std::size_t matches = 0;
        double weightDifference = 0.0;

        while (leftIndex < left.size() && rightIndex < right.size())
        {
            const Gene& leftGene = left[leftIndex];
            const Gene& rightGene = right[rightIndex];
            if (older(leftGene, rightGene))
            {
                ++leftIndex;
            }
            else if (older(rightGene, leftGene))
            {
                ++rightIndex;
            }
            else
            {
                ++matches;
                weightDifference += std::abs(leftGene.weight - rightGene.weight);
                ++leftIndex;
                ++rightIndex;
            }
        }

        // A split in a small genome should be able to found a new species.
        const std::size_t largestSize = (std::max)(left.size(), right.size());
        const std::size_t unmatched = left.size() + right.size() - 2 * matches;
        double difference = static_cast<double>(unmatched);
        if (largestSize >= 20)
        {
            difference /= static_cast<double>(largestSize);
        }

        if (matches > 0)
        {
            difference += 0.45 * weightDifference / static_cast<double>(matches);
        }

        return difference;
    }

    Genome mate(const Member& first, const Member& second)
    {
        // Copy the fitter parent's topology so crossover cannot introduce cycles.
        bool useFirst = first.score > second.score;
        if (first.score == second.score)
        {
            useFirst = random() < 0.5;
        }

        const Member* primary = &first;
        const Member* secondary = &second;
        if (!useFirst)
        {
            std::swap(primary, secondary);
        }

        Genome child = primary->genes;
        auto other = secondary->genes.begin();
        const auto end = secondary->genes.end();
        for (Gene& gene : child)
        {
            while (other != end && older(*other, gene))
            {
                ++other;
            }

            if (other == end)
            {
                break;
            }

            if (other->innovation == gene.innovation && random() < 0.5)
            {
                gene.weight = other->weight;
            }
        }

        return child;
    }

    void split(Genome& genome)
    {
        const unsigned index = pick(static_cast<unsigned>(genome.size()));
        const Gene original = genome[index];
        if (!original.enabled)
        {
            return;
        }

        // Splitting the same ancestral connection must reuse the hidden node ID.
        auto [entry, added] = splits.try_emplace(original.innovation, nextNode);
        if (added)
        {
            ++nextNode;
        }

        const unsigned node = entry->second;
        genome[index].enabled = false;
        genome.push_back(makeLink(original.from, node, 1.0));
        genome.push_back(makeLink(node, original.to, original.weight));
    }

    static bool hasConnection(const Genome& genes, unsigned source, unsigned destination)
    {
        bool found = false;
        for (const Gene& gene : genes)
        {
            if (gene.from == source && gene.to == destination)
            {
                found = true;
                break;
            }
        }

        return found;
    }

    static bool wouldCreateCycle(const Genome& genes, unsigned source, unsigned destination)
    {
        // Adding source -> destination closes a cycle if destination reaches source.
        std::set<unsigned> reached{destination};
        std::vector<unsigned> pending{destination};

        while (!pending.empty())
        {
            const unsigned node = pending.back();
            pending.pop_back();

            for (const Gene& gene : genes)
            {
                if (!gene.enabled || gene.from != node)
                {
                    continue;
                }

                const bool firstVisit = reached.insert(gene.to).second;
                if (firstVisit)
                {
                    pending.push_back(gene.to);
                }
            }
        }

        const bool createsCycle = reached.contains(source);
        return createsCycle;
    }

    void connect(Genome& genes)
    {
        std::vector<unsigned> sources;
        std::vector<unsigned> targets;
        for (unsigned input = 0; input <= config.inputs; ++input)
        {
            sources.push_back(input);
        }

        for (unsigned output = 1; output <= config.outputs; ++output)
        {
            targets.push_back(config.inputs + output);
        }

        // Hidden nodes can be either end of a new connection.
        const unsigned lastOutput = config.inputs + config.outputs;
        for (const Gene& gene : genes)
        {
            if (gene.to <= lastOutput)
            {
                continue;
            }

            auto existing = std::find(sources.begin(), sources.end(), gene.to);
            if (existing == sources.end())
            {
                sources.push_back(gene.to);
                targets.push_back(gene.to);
            }
        }

        if (targets.size() == config.outputs)
        {
            return; // No hidden nodes and all direct connections already exist.
        }

        constexpr unsigned maxAttempts = 24;
        for (unsigned attempt = 0; attempt < maxAttempts; ++attempt)
        {
            const unsigned source = sources[pick(static_cast<unsigned>(sources.size()))];
            const unsigned destination = targets[pick(static_cast<unsigned>(targets.size()))];
            if (source == destination || hasConnection(genes, source, destination))
            {
                continue;
            }

            if (wouldCreateCycle(genes, source, destination))
            {
                continue;
            }

            genes.push_back(makeLink(source, destination, randomWeight()));
            break;
        }
    }

    void mutate(Genome& genes)
    {
        const double rate = std::clamp(3.0 / genes.size(), 0.03, 0.8);
        std::normal_distribution<double> noise(0.0, 0.6);

        for (Gene& gene : genes)
        {
            if (!gene.enabled || random() >= rate)
            {
                continue;
            }

            if (random() < 0.08)
            {
                gene.weight = randomWeight();
            }
            else
            {
                gene.weight = std::clamp(gene.weight + noise(rng), -10.0, 10.0);
            }
        }

        if (random() < config.split_rate)
        {
            split(genes);
        }

        if (random() < config.link_rate)
        {
            connect(genes);
        }

        std::sort(genes.begin(), genes.end(), older);
    }

    void assignSpecies(unsigned index)
    {
        const Genome& genome = pool[index].genes;
        for (Species& group : groups)
        {
            const double difference = distance(genome, group.representative);
            if (difference < threshold)
            {
                group.members.push_back(index);
                return;
            }
        }

        groups.push_back({genome, {index}});
    }

    void classify()
    {
        for (Species& group : groups)
        {
            group.members.clear();
        }

        for (unsigned index = 0; index < pool.size(); ++index)
        {
            assignSpecies(index);
        }

        auto isEmpty = [](const Species& group)
        {
            const bool empty = group.members.empty();
            return empty;
        };
        std::erase_if(groups, isEmpty);

        auto higherScore = [this](unsigned left, unsigned right)
        {
            const bool better = pool[left].score > pool[right].score;
            return better;
        };

        for (Species& group : groups)
        {
            std::sort(group.members.begin(), group.members.end(), higherScore);
            group.representative = pool[group.members.front()].genes;
        }

        if (groups.size() > config.target_species)
        {
            threshold += 0.08;
        }
        else if (groups.size() < config.target_species)
        {
            threshold = (std::max)(0.10, threshold - 0.08);
        }
    }

    const Member& selectParent(const Species& group)
    {
        // Members are sorted best first. Keep the best of three random picks.
        const unsigned count = static_cast<unsigned>(group.members.size());
        const unsigned first = pick(count);
        const unsigned second = pick(count);
        const unsigned third = pick(count);
        const unsigned rank = (std::min)({first, second, third});
        const unsigned index = group.members[rank];
        const Member& parent = pool[index];
        return parent;
    }

    void breed()
    {
        double lowestScore = pool.front().score;
        for (const Member& member : pool)
        {
            lowestScore = (std::min)(lowestScore, member.score);
        }

        std::vector<Member> next;
        next.reserve(pool.size());
        Values speciesWeights;

        for (const Species& group : groups)
        {
            // Fitness sharing gives each species a weight based on its mean score.
            double mean = 0.0;
            for (unsigned index : group.members)
            {
                mean += (pool[index].score - lowestScore) / group.members.size();
            }

            speciesWeights.push_back(mean + 1e-10);
            const Member& leader = pool[group.members.front()];
            if (group.members.size() >= 4 || leader.score == best.score)
            {
                next.push_back(leader);
            }
        }

        std::discrete_distribution<unsigned> chooseSpecies(speciesWeights.begin(), speciesWeights.end());
        while (next.size() < pool.size())
        {
            const Species& group = groups[chooseSpecies(rng)];
            const Member& parent = selectParent(group);
            Genome child;
            if (random() < config.crossover_rate)
            {
                const Member& partner = selectParent(group);
                child = mate(parent, partner);
            }
            else
            {
                child = parent.genes;
            }

            mutate(child);
            next.push_back({std::move(child)});
        }

        pool.swap(next);
    }
};
} // namespace Titan::AI::NEAT
