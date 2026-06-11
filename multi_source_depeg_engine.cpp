// Multi-source stablecoin depeg monitoring engine.

#include <iostream>
#include <vector>
#include <unordered_map>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <memory>
#include <cmath>
#include <algorithm>
#include <string>
#include <fstream>
#include <sstream>
#include <future>
#include <iomanip>
#include <random>
#include <functional>
#include <cstdlib>

// External libraries required for the optional multi-source target.
#include <curl/curl.h>  // For HTTP requests
#include <nlohmann/json.hpp>  // For JSON parsing
#include <sqlite3.h>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/client.hpp>

// Forward declarations
class FeatureEngineer;

using namespace std;
using namespace std::chrono;
using json = nlohmann::json;

string get_environment_variable(const char* name) {
    const char* value = getenv(name);
    return value == nullptr ? string() : string(value);
}

double sample_beta_distribution(double alpha, double beta) {
    static random_device rd;
    static mt19937 gen(rd());
    gamma_distribution<> alpha_dist(alpha, 1.0);
    gamma_distribution<> beta_dist(beta, 1.0);

    const double x = alpha_dist(gen);
    const double y = beta_dist(gen);
    const double total = x + y;
    return total > 0.0 ? x / total : 0.0;
}

// Configuration constants
const double DEPEG_THRESHOLD = 0.005; // 0.5% deviation threshold
const int MAX_HISTORICAL_POINTS = 10000;
const int ALERT_LATENCY_MS = 5;
const int MAX_PROCESSING_RATE = 5000; // data points per second

// System Configuration
struct SystemConfig {
    // Alert thresholds
    double low_risk_threshold = 0.3;
    double medium_risk_threshold = 0.5;
    double high_risk_threshold = 0.7;
    double critical_risk_threshold = 0.85;
    
    // Historical analysis parameters
    int historical_lookback_days = 365;
    double pattern_similarity_threshold = 0.8;
    
    // Performance requirements
    int max_alert_latency_ms = 5;
    int max_processing_rate = 5000;
    
    // Data source weights
    double price_weight = 0.3;
    double volume_weight = 0.2;
    double onchain_weight = 0.25;
    double sentiment_weight = 0.15;
    double defi_weight = 0.1;
};

// Enhanced Data Structures
struct MarketData {
    string symbol;
    double price;
    double volume;
    uint64_t timestamp;
    double liquidity_depth;
    double volatility;
};

struct OnChainMetrics {
    string symbol;
    double large_tx_volume;
    double whale_activity;
    double protocol_outflows;
    double reserve_ratio;
    uint64_t timestamp;
};

struct SentimentData {
    string symbol;
    double twitter_sentiment;
    double reddit_sentiment;
    double news_sentiment;
    int mention_volume;
    uint64_t timestamp;
};

struct DeFiProtocolData {
    string protocol_name;
    string symbol;
    double tvl;
    double liquidity_depth;
    double yield_rate;
    double utilization_rate;
    uint64_t timestamp;
};

struct BridgeActivity {
    string bridge_name;
    string from_chain;
    string to_chain;
    string symbol;
    double volume;
    int transaction_count;
    uint64_t timestamp;
};

struct RiskScore {
    string symbol;
    double probability;
    double confidence;
    string risk_level;
    vector<string> trigger_factors;
    uint64_t timestamp;
};

struct Alert {
    string symbol;
    string risk_level;
    double probability;
    string message;
    uint64_t timestamp;
    vector<string> triggers;
};

// Thread-safe circular buffer for time series data
template<typename T>
class CircularBuffer {
private:
    vector<T> buffer;
    size_t head = 0;
    size_t tail = 0;
    size_t size = 0;
    size_t capacity;
    mutable mutex mtx;

public:
    explicit CircularBuffer(size_t cap = 0) : capacity(cap) {
        if (capacity > 0) {
            buffer.resize(capacity);
        }
    }

    void push(const T& item) {
        lock_guard<mutex> lock(mtx);
        if (capacity == 0) return;
        buffer[tail] = item;
        tail = (tail + 1) % capacity;
        if (size < capacity) {
            size++;
        } else {
            head = (head + 1) % capacity;
        }
    }

    vector<T> get_recent(size_t count) const {
        lock_guard<mutex> lock(mtx);
        vector<T> result;
        if (size == 0) return result;
        count = min(count, size);
        result.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            result.push_back(buffer[(head + size - 1 - i) % capacity]);
        }
        reverse(result.begin(), result.end());
        return result;
    }

    size_t get_size() const {
        lock_guard<mutex> lock(mtx);
        return size;
    }
};

// Historical Data Manager
class HistoricalDataManager {
private:
    string database_path;
    sqlite3* db;

public:
    HistoricalDataManager(const string& db_path = "stablecoin_data.db") : database_path(db_path) {
        if (sqlite3_open(database_path.c_str(), &db) != SQLITE_OK) {
            throw runtime_error("Cannot open database: " + string(sqlite3_errmsg(db)));
        }
        create_tables();
    }

    ~HistoricalDataManager() {
        sqlite3_close(db);
    }

    void store_market_data(const MarketData& data) {
        const char* sql = "INSERT INTO market_data (symbol, price, volume, timestamp, liquidity_depth, volatility) VALUES (?, ?, ?, ?, ?, ?)";
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        sqlite3_bind_text(stmt, 1, data.symbol.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 2, data.price);
        sqlite3_bind_double(stmt, 3, data.volume);
        sqlite3_bind_int64(stmt, 4, data.timestamp);
        sqlite3_bind_double(stmt, 5, data.liquidity_depth);
        sqlite3_bind_double(stmt, 6, data.volatility);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    void store_sentiment_data(const SentimentData& data) {
        const char* sql = "INSERT INTO sentiment_data (symbol, twitter_sentiment, reddit_sentiment, news_sentiment, mention_volume, timestamp) VALUES (?, ?, ?, ?, ?, ?)";
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        sqlite3_bind_text(stmt, 1, data.symbol.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 2, data.twitter_sentiment);
        sqlite3_bind_double(stmt, 3, data.reddit_sentiment);
        sqlite3_bind_double(stmt, 4, data.news_sentiment);
        sqlite3_bind_int(stmt, 5, data.mention_volume);
        sqlite3_bind_int64(stmt, 6, data.timestamp);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    vector<MarketData> retrieve_historical_data(const string& symbol, uint64_t start_time, uint64_t end_time) {
        vector<MarketData> result;
        const char* sql = "SELECT symbol, price, volume, timestamp, liquidity_depth, volatility FROM market_data WHERE symbol = ? AND timestamp BETWEEN ? AND ? ORDER BY timestamp";
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        sqlite3_bind_text(stmt, 1, symbol.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int64(stmt, 2, start_time);
        sqlite3_bind_int64(stmt, 3, end_time);
        
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            MarketData data;
            data.symbol = string(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
            data.price = sqlite3_column_double(stmt, 1);
            data.volume = sqlite3_column_double(stmt, 2);
            data.timestamp = sqlite3_column_int64(stmt, 3);
            data.liquidity_depth = sqlite3_column_double(stmt, 4);
            data.volatility = sqlite3_column_double(stmt, 5);
            result.push_back(data);
        }
        sqlite3_finalize(stmt);
        return result;
    }

private:
    void create_tables() {
        const char* market_data_sql = R"(
            CREATE TABLE IF NOT EXISTS market_data (
                symbol TEXT,
                price REAL,
                volume REAL,
                timestamp INTEGER,
                liquidity_depth REAL,
                volatility REAL
            )
        )";
        
        const char* sentiment_data_sql = R"(
            CREATE TABLE IF NOT EXISTS sentiment_data (
                symbol TEXT,
                twitter_sentiment REAL,
                reddit_sentiment REAL,
                news_sentiment REAL,
                mention_volume INTEGER,
                timestamp INTEGER
            )
        )";

        sqlite3_exec(db, market_data_sql, 0, 0, 0);
        sqlite3_exec(db, sentiment_data_sql, 0, 0, 0);
    }
};

// Enhanced Feature Engineering
class FeatureEngineer {
public:
    struct Features {
        double price_deviation;
        double volatility_1h;
        double volatility_4h;
        double volatility_24h;
        double volume_ratio_1h;
        double volume_ratio_4h;
        double volume_ratio_24h;
        double large_tx_volume;
        double whale_activity;
        double protocol_outflows;
        double reserve_ratio;
        double price_momentum_1h;
        double price_momentum_4h;
        double volume_momentum_1h;
        double sentiment_score;
        double defi_risk_score;
        double bridge_risk_factor;
        double pattern_similarity;
    };

    Features calculate_features(const vector<MarketData>& market_data,
                               const vector<OnChainMetrics>& onchain_data,
                               double sentiment_score = 0.0,
                               double defi_risk = 0.0,
                               double bridge_risk = 0.0,
                               double pattern_sim = 0.0) {
        Features features = {};
        if (market_data.empty()) return features;

        const auto& latest = market_data.back();

        // Price deviation from peg
        features.price_deviation = abs(latest.price - 1.0);

        // Volatility calculations
        features.volatility_1h = calculate_volatility(market_data, 3600);
        features.volatility_4h = calculate_volatility(market_data, 3600 * 4);
        features.volatility_24h = calculate_volatility(market_data, 3600 * 24);

        // Volume ratios
        features.volume_ratio_1h = calculate_volume_ratio(market_data, 3600);
        features.volume_ratio_4h = calculate_volume_ratio(market_data, 3600 * 4);
        features.volume_ratio_24h = calculate_volume_ratio(market_data, 3600 * 24);

        // Price momentum
        features.price_momentum_1h = calculate_price_momentum(market_data, 3600);
        features.price_momentum_4h = calculate_price_momentum(market_data, 3600 * 4);

        // Volume momentum
        features.volume_momentum_1h = calculate_volume_momentum(market_data, 3600);

        // On-chain features
        if (!onchain_data.empty()) {
            const auto& latest_onchain = onchain_data.back();
            features.large_tx_volume = latest_onchain.large_tx_volume;
            features.whale_activity = latest_onchain.whale_activity;
            features.protocol_outflows = latest_onchain.protocol_outflows;
            features.reserve_ratio = latest_onchain.reserve_ratio;
        }

        // New features
        features.sentiment_score = sentiment_score;
        features.defi_risk_score = defi_risk;
        features.bridge_risk_factor = bridge_risk;
        features.pattern_similarity = pattern_sim;

        return features;
    }

private:
    double calculate_volatility(const vector<MarketData>& data, int seconds) {
        if (data.size() < 2) return 0.0;
        uint64_t now = data.back().timestamp;
        vector<double> prices;
        for(auto it = data.rbegin(); it != data.rend(); ++it) {
            if (now - it->timestamp > (uint64_t)seconds * 1000000000) break;
            prices.push_back(it->price);
        }
        if (prices.size() < 2) return 0.0;
        
        vector<double> returns;
        for (size_t i = 1; i < prices.size(); ++i) {
            returns.push_back(log(prices[i-1] / prices[i]));
        }
        return calculate_std_dev(returns);
    }

    double calculate_volume_ratio(const vector<MarketData>& data, int seconds) {
        if (data.empty()) return 1.0;
        double current_volume = data.back().volume;
        double avg_volume = calculate_average_volume(data, seconds);
        return avg_volume > 0 ? current_volume / avg_volume : 1.0;
    }

    double calculate_price_momentum(const vector<MarketData>& data, int seconds) {
        if (data.size() < 2) return 0.0;
        const auto& latest_price = data.back().price;
        double old_price = -1.0;
        uint64_t now = data.back().timestamp;

        for(auto it = data.rbegin(); it != data.rend(); ++it) {
            if (now - it->timestamp > (uint64_t)seconds * 1000000000) {
                old_price = it->price;
                break;
            }
        }
        if(old_price < 0 && data.size() > 1) old_price = data.front().price;
        if(old_price < 0) return 0.0;

        return (latest_price - old_price) / old_price;
    }

    double calculate_volume_momentum(const vector<MarketData>& data, int seconds) {
        if (data.size() < 2) return 0.0;
        const auto& latest_volume = data.back().volume;
        double old_volume = -1.0;
        uint64_t now = data.back().timestamp;

        for(auto it = data.rbegin(); it != data.rend(); ++it) {
            if (now - it->timestamp > (uint64_t)seconds * 1000000000) {
                old_volume = it->volume;
                break;
            }
        }
        if(old_volume < 0 && data.size() > 1) old_volume = data.front().volume;
        if(old_volume < 0) return 0.0;
        
        return (latest_volume - old_volume) / old_volume;
    }

    double calculate_average_volume(const vector<MarketData>& data, int seconds) {
        if (data.empty()) return 0.0;
        uint64_t now = data.back().timestamp;
        double sum = 0.0;
        int count = 0;
        for(auto it = data.rbegin(); it != data.rend(); ++it) {
            if (now - it->timestamp > (uint64_t)seconds * 1000000000) break;
            sum += it->volume;
            count++;
        }
        return count > 0 ? sum / count : 0.0;
    }

    double calculate_std_dev(const vector<double>& values) {
        if (values.empty()) return 0.0;
        double mean = 0.0;
        for (double val : values) mean += val;
        mean /= values.size();
        double variance = 0.0;
        for (double val : values) {
            variance += (val - mean) * (val - mean);
        }
        variance /= values.size();
        return sqrt(variance);
    }
};

// Historical Pattern Analyzer
class HistoricalPatternAnalyzer {
private:
    struct DepegEvent {
        string symbol;
        uint64_t start_timestamp;
        uint64_t end_timestamp;
        double max_deviation;
        double duration_hours;
        vector<string> trigger_factors;
        double recovery_time;
    };
    
    vector<DepegEvent> historical_depegs;
    HistoricalDataManager* data_manager;

public:
    HistoricalPatternAnalyzer(HistoricalDataManager* dm) : data_manager(dm) {
        load_historical_depeg_events();
    }

    void load_historical_depeg_events() {
        // Load known historical depeg events
        DepegEvent usdc_march_2023;
        usdc_march_2023.symbol = "USDC";
        usdc_march_2023.start_timestamp = 1678492800; // March 11, 2023
        usdc_march_2023.end_timestamp = 1678665600; // March 13, 2023
        usdc_march_2023.max_deviation = 0.12; // 12% depeg
        usdc_march_2023.duration_hours = 48;
        usdc_march_2023.trigger_factors = {"Banking crisis", "SVB collapse", "Circle exposure"};
        usdc_march_2023.recovery_time = 24;
        historical_depegs.push_back(usdc_march_2023);

        // Add more historical events...
    }

    double calculate_pattern_similarity(const string& symbol, const FeatureEngineer::Features& current_features) {
        double max_similarity = 0.0;
        
        for (const auto& event : historical_depegs) {
            if (event.symbol == symbol) {
                // Calculate similarity based on feature patterns
                double similarity = 0.0;
                // Simplified similarity calculation
                similarity += (1.0 - abs(current_features.price_deviation - event.max_deviation)) * 0.3;
                similarity += (current_features.volatility_1h > 0.01 ? 0.2 : 0.0);
                similarity += (current_features.whale_activity > 50 ? 0.2 : 0.0);
                similarity += (current_features.protocol_outflows > 1000000 ? 0.3 : 0.0);
                
                max_similarity = max(max_similarity, similarity);
            }
        }
        
        return max_similarity;
    }

    vector<DepegEvent> find_similar_patterns(const string& symbol, double similarity_threshold) {
        vector<DepegEvent> similar_events;
        
        for (const auto& event : historical_depegs) {
            if (event.symbol == symbol) {
                // Simplified pattern matching
                similar_events.push_back(event);
            }
        }
        
        return similar_events;
    }
};

// Sentiment Analyzer
class SentimentAnalyzer {
private:
    CircularBuffer<SentimentData> sentiment_buffer;

public:
    SentimentAnalyzer() : sentiment_buffer(1000) {}

    void fetch_twitter_sentiment(const string& symbol) {
        // Simulate Twitter API call
        SentimentData data;
        data.symbol = symbol;
        data.twitter_sentiment = generate_realistic_sentiment();
        data.mention_volume = generate_realistic_mentions();
        data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        sentiment_buffer.push(data);
    }

    void fetch_reddit_sentiment(const string& symbol) {
        // Simulate Reddit API call
        auto recent = sentiment_buffer.get_recent(1);
        if (!recent.empty()) {
            recent[0].reddit_sentiment = generate_realistic_sentiment();
        }
    }

    void fetch_news_sentiment(const string& symbol) {
        // Simulate News API call
        auto recent = sentiment_buffer.get_recent(1);
        if (!recent.empty()) {
            recent[0].news_sentiment = generate_realistic_sentiment();
        }
    }

    double calculate_composite_sentiment(const string& symbol) {
        auto recent_data = sentiment_buffer.get_recent(10);
        if (recent_data.empty()) return 0.0;

        double total_sentiment = 0.0;
        int count = 0;
        
        for (const auto& data : recent_data) {
            if (data.symbol == symbol) {
                total_sentiment += (data.twitter_sentiment * 0.4 + 
                                 data.reddit_sentiment * 0.3 + 
                                 data.news_sentiment * 0.3);
                count++;
            }
        }
        
        return count > 0 ? total_sentiment / count : 0.0;
    }

private:
    double generate_realistic_sentiment() {
        static random_device rd;
        static mt19937 gen(rd());
        static normal_distribution<> dis(0.0, 0.3);
        return max(-1.0, min(1.0, dis(gen)));
    }

    int generate_realistic_mentions() {
        static random_device rd;
        static mt19937 gen(rd());
        static poisson_distribution<> dis(100);
        return dis(gen);
    }
};

// DeFi Protocol Monitor
class DeFiProtocolMonitor {
private:
    unordered_map<string, CircularBuffer<DeFiProtocolData>> protocol_buffers;

public:
    DeFiProtocolMonitor() {
        vector<string> protocols = {"Uniswap", "Curve", "Aave", "Compound"};
        for (const auto& protocol : protocols) {
            protocol_buffers[protocol] = CircularBuffer<DeFiProtocolData>(1000);
        }
    }

    void fetch_uniswap_data(const string& symbol) {
        DeFiProtocolData data;
        data.protocol_name = "Uniswap";
        data.symbol = symbol;
        data.tvl = generate_realistic_tvl();
        data.liquidity_depth = generate_realistic_liquidity();
        data.yield_rate = generate_realistic_yield();
        data.utilization_rate = generate_realistic_utilization();
        data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        protocol_buffers["Uniswap"].push(data);
    }

    void fetch_curve_data(const string& symbol) {
        DeFiProtocolData data;
        data.protocol_name = "Curve";
        data.symbol = symbol;
        data.tvl = generate_realistic_tvl();
        data.liquidity_depth = generate_realistic_liquidity();
        data.yield_rate = generate_realistic_yield();
        data.utilization_rate = generate_realistic_utilization();
        data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        protocol_buffers["Curve"].push(data);
    }

    void fetch_aave_data(const string& symbol) {
        DeFiProtocolData data;
        data.protocol_name = "Aave";
        data.symbol = symbol;
        data.tvl = generate_realistic_tvl();
        data.liquidity_depth = generate_realistic_liquidity();
        data.yield_rate = generate_realistic_yield();
        data.utilization_rate = generate_realistic_utilization();
        data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        protocol_buffers["Aave"].push(data);
    }

    double calculate_protocol_risk_score(const string& symbol) {
        double risk_score = 0.0;
        int protocol_count = 0;

        for (auto const& [protocol_name, buffer] : protocol_buffers) {
            auto recent_data = buffer.get_recent(5);
            for (const auto& data : recent_data) {
                if (data.symbol == symbol) {
                    // Calculate risk based on TVL changes, utilization, etc.
                    risk_score += (data.utilization_rate > 0.8 ? 0.3 : 0.0);
                    risk_score += (data.yield_rate > 0.1 ? 0.2 : 0.0);
                    protocol_count++;
                    break;
                }
            }
        }

        return protocol_count > 0 ? risk_score / protocol_count : 0.0;
    }

private:
    double generate_realistic_tvl() {
        static random_device rd;
        static mt19937 gen(rd());
        static lognormal_distribution<> dis(18.0, 0.5);
        return dis(gen);
    }

    double generate_realistic_liquidity() {
        static random_device rd;
        static mt19937 gen(rd());
        static lognormal_distribution<> dis(15.0, 0.3);
        return dis(gen);
    }

    double generate_realistic_yield() {
        static random_device rd;
        static mt19937 gen(rd());
        static gamma_distribution<> dis(2.0, 0.02);
        return dis(gen);
    }

    double generate_realistic_utilization() {
        return sample_beta_distribution(2.0, 3.0);
    }
};

// Bridge Monitor
class BridgeMonitor {
private:
    CircularBuffer<BridgeActivity> bridge_buffer;

public:
    BridgeMonitor() : bridge_buffer(1000) {}

    void monitor_bridge_flows(const string& symbol) {
        vector<string> bridges = {"Polygon", "Arbitrum", "Optimism", "Avalanche"};
        
        for (const auto& bridge : bridges) {
            BridgeActivity activity;
            activity.bridge_name = bridge;
            activity.from_chain = "Ethereum";
            activity.to_chain = bridge;
            activity.symbol = symbol;
            activity.volume = generate_realistic_bridge_volume();
            activity.transaction_count = generate_realistic_tx_count();
            activity.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
            bridge_buffer.push(activity);
        }
    }

    double calculate_bridge_risk_factor(const string& symbol) {
        auto recent_activities = bridge_buffer.get_recent(50);
        double total_volume = 0.0;
        int count = 0;

        for (const auto& activity : recent_activities) {
            if (activity.symbol == symbol) {
                total_volume += activity.volume;
                count++;
            }
        }

        // High bridge activity might indicate instability
        double avg_volume = count > 0 ? total_volume / count : 0.0;
        return min(1.0, avg_volume / 10000000.0); // Normalize to 0-1
    }

private:
    double generate_realistic_bridge_volume() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(0.0001);
        return 100000 + dis(gen);
    }

    int generate_realistic_tx_count() {
        static random_device rd;
        static mt19937 gen(rd());
        static poisson_distribution<> dis(50);
        return dis(gen);
    }
};

// Advanced ML Predictor
class AdvancedMLPredictor {
private:
    struct NeuralNetwork {
        vector<vector<double>> weights;
        vector<double> biases;
        function<double(double)> activation_function;
    };
    
    vector<NeuralNetwork> ensemble_models;
    vector<double> feature_weights;
    SystemConfig config;

public:
    AdvancedMLPredictor(const SystemConfig& cfg) : config(cfg) {
        // Initialize with enhanced feature weights
        feature_weights = {
            0.12, // price_deviation
            0.10, // volatility_1h
            0.08, // volatility_4h
            0.06, // volatility_24h
            0.08, // volume_ratio_1h
            0.07, // volume_ratio_4h
            0.06, // volume_ratio_24h
            0.05, // large_tx_volume
            0.05, // whale_activity
            0.05, // protocol_outflows
            0.04, // reserve_ratio
            0.05, // price_momentum_1h
            0.03, // price_momentum_4h
            0.02, // volume_momentum_1h
            0.05, // sentiment_score
            0.06, // defi_risk_score
            0.04, // bridge_risk_factor
            0.06  // pattern_similarity
        };
        
        initialize_ensemble_models();
    }

    double predict_depeg_probability(const FeatureEngineer::Features& features) {
        vector<double> feature_vector = {
            features.price_deviation,
            features.volatility_1h,
            features.volatility_4h,
            features.volatility_24h,
            features.volume_ratio_1h,
            features.volume_ratio_4h,
            features.volume_ratio_24h,
            features.large_tx_volume / 1000000.0,
            features.whale_activity / 100.0,
            features.protocol_outflows / 1000000.0,
            features.reserve_ratio,
            features.price_momentum_1h,
            features.price_momentum_4h,
            features.volume_momentum_1h,
            features.sentiment_score,
            features.defi_risk_score,
            features.bridge_risk_factor,
            features.pattern_similarity
        };

        // Ensemble prediction
        double total_prediction = 0.0;
        for (const auto& model : ensemble_models) {
            total_prediction += predict_with_model(model, feature_vector);
        }
        
        double avg_prediction = total_prediction / ensemble_models.size();
        
        // Weighted scoring
        double weighted_score = 0.0;
        for (size_t i = 0; i < feature_vector.size(); ++i) {
            weighted_score += feature_vector[i] * feature_weights[i];
        }
        
        return (avg_prediction + weighted_score) / 2.0;
    }

    string get_risk_level(double probability) {
        if (probability > config.critical_risk_threshold) return "CRITICAL";
        if (probability > config.high_risk_threshold) return "HIGH";
        if (probability > config.medium_risk_threshold) return "MEDIUM";
        return "LOW";
    }

    void update_model_weights(const FeatureEngineer::Features& features, bool actual_depeg) {
        // Simple online learning - adjust weights based on prediction accuracy
        double predicted_prob = predict_depeg_probability(features);
        double error = actual_depeg ? (1.0 - predicted_prob) : (0.0 - predicted_prob);
        
        // Update feature weights (simplified gradient descent)
        double learning_rate = 0.01;
        vector<double> feature_vector = {
            features.price_deviation, features.volatility_1h, features.volatility_4h, 
            features.volatility_24h, features.volume_ratio_1h, features.volume_ratio_4h,
            features.volume_ratio_24h, features.large_tx_volume, features.whale_activity,
            features.protocol_outflows, features.reserve_ratio, features.price_momentum_1h,
            features.price_momentum_4h, features.volume_momentum_1h, features.sentiment_score,
            features.defi_risk_score, features.bridge_risk_factor, features.pattern_similarity
        };
        for (size_t i = 0; i < feature_weights.size(); ++i) {
            feature_weights[i] += learning_rate * error * feature_vector[i];
        }
    }

private:
    void initialize_ensemble_models() {
        static random_device rd;
        static mt19937 gen(rd());
        static normal_distribution<> dis(0.0, 0.1);

        for (int i = 0; i < 5; ++i) { // Create 5 models
            NeuralNetwork model;
            model.weights.resize(1, vector<double>(feature_weights.size()));
            model.biases.resize(1);
            model.activation_function = [](double x) { return 1.0 / (1.0 + exp(-x)); }; // Sigmoid
            
            for (auto& weight : model.weights[0]) {
                weight = dis(gen);
            }
            model.biases[0] = dis(gen);
            
            ensemble_models.push_back(model);
        }
    }

    double predict_with_model(const NeuralNetwork& model, const vector<double>& features) {
        double output = model.biases[0];
        for (size_t i = 0; i < features.size(); ++i) {
            output += model.weights[0][i] * features[i];
        }
        return model.activation_function(output);
    }
};

// Performance Tracker
class PerformanceTracker {
private:
    struct PredictionRecord {
        string symbol;
        double predicted_probability;
        bool actual_depeg_occurred;
        uint64_t prediction_timestamp;
        uint64_t validation_timestamp;
    };
    
    vector<PredictionRecord> prediction_history;
    mutex history_mutex;

public:
    void record_prediction(const string& symbol, double probability) {
        lock_guard<mutex> lock(history_mutex);
        PredictionRecord record;
        record.symbol = symbol;
        record.predicted_probability = probability;
        record.actual_depeg_occurred = false; // Will be updated later
        record.prediction_timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        record.validation_timestamp = 0;
        prediction_history.push_back(record);
    }

    void validate_prediction(const string& symbol, bool actual_outcome) {
        lock_guard<mutex> lock(history_mutex);
        // Find recent predictions for this symbol and validate them
        uint64_t current_time = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        
        for (auto& record : prediction_history) {
            if (record.symbol == symbol && 
                record.validation_timestamp == 0 && 
                (current_time - record.prediction_timestamp) < (24 * 3600 * 1000000000ULL)) {
                record.actual_depeg_occurred = actual_outcome;
                record.validation_timestamp = current_time;
            }
        }
    }

    double calculate_accuracy() {
        lock_guard<mutex> lock(history_mutex);
        int correct_predictions = 0;
        int total_predictions = 0;
        
        for (const auto& record : prediction_history) {
            if (record.validation_timestamp > 0) {
                bool predicted_depeg = record.predicted_probability > 0.5;
                if (predicted_depeg == record.actual_depeg_occurred) {
                    correct_predictions++;
                }
                total_predictions++;
            }
        }
        
        return total_predictions > 0 ? static_cast<double>(correct_predictions) / total_predictions : 0.0;
    }

    double calculate_precision() {
        lock_guard<mutex> lock(history_mutex);
        int true_positives = 0;
        int false_positives = 0;
        
        for (const auto& record : prediction_history) {
            if (record.validation_timestamp > 0 && record.predicted_probability > 0.5) {
                if (record.actual_depeg_occurred) {
                    true_positives++;
                } else {
                    false_positives++;
                }
            }
        }
        
        return (true_positives + false_positives) > 0 ? 
               static_cast<double>(true_positives) / (true_positives + false_positives) : 0.0;
    }

    double calculate_recall() {
        lock_guard<mutex> lock(history_mutex);
        int true_positives = 0;
        int false_negatives = 0;
        
        for (const auto& record : prediction_history) {
            if (record.validation_timestamp > 0 && record.actual_depeg_occurred) {
                if (record.predicted_probability > 0.5) {
                    true_positives++;
                } else {
                    false_negatives++;
                }
            }
        }
        
        return (true_positives + false_negatives) > 0 ? 
               static_cast<double>(true_positives) / (true_positives + false_negatives) : 0.0;
    }

    void generate_performance_report() {
        cout << "\n  Model Performance\n";
        cout << "  -----------------\n";
        cout << "  Accuracy: " << calculate_accuracy() * 100 << "%\n";
        cout << "  Precision: " << calculate_precision() * 100 << "%\n";
        cout << "  Recall: " << calculate_recall() * 100 << "%\n";
    }
};

// Error Handling and Resilience
class ErrorHandler {
private:
    enum class ErrorSeverity { LOW, MEDIUM, HIGH };
    struct ErrorRecord {
        string service_name;
        string error_message;
        ErrorSeverity severity;
        uint64_t timestamp;
    };
    
    vector<ErrorRecord> error_log;
    unordered_map<string, int> service_failure_counts;
    unordered_map<string, bool> circuit_breakers;
    mutex error_mutex;

public:
    void handle_api_failure(const string& api_name, const string& error_message) {
        lock_guard<mutex> lock(error_mutex);
        
        ErrorRecord record;
        record.service_name = api_name;
        record.error_message = error_message;
        record.severity = ErrorSeverity::MEDIUM;
        record.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        error_log.push_back(record);
        
        service_failure_counts[api_name]++;
        
        if (service_failure_counts[api_name] > 5) {
            implement_circuit_breaker(api_name);
        }
        
        cout << "API Failure in " << api_name << ": " << error_message << endl;
    }

    void handle_data_validation_error(const string& symbol, const string& data_type) {
        lock_guard<mutex> lock(error_mutex);
        
        ErrorRecord record;
        record.service_name = "DataValidation";
        record.error_message = "Invalid " + data_type + " data for " + symbol;
        record.severity = ErrorSeverity::LOW;
        record.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
        error_log.push_back(record);
        
        cout << "Data Validation Error: " << record.error_message << endl;
    }

    void implement_circuit_breaker(const string& service_name) {
        circuit_breakers[service_name] = true;
        cout << "Circuit breaker tripped for service: " << service_name << endl;
        // Reset after a timeout
        thread([this, service_name]() {
            this_thread::sleep_for(minutes(5));
            circuit_breakers[service_name] = false;
            cout << "Circuit breaker reset for service: " << service_name << endl;
        }).detach();
    }

    bool is_service_available(const string& service_name) {
        lock_guard<mutex> lock(error_mutex);
        return circuit_breakers.find(service_name) == circuit_breakers.end() || 
               !circuit_breakers[service_name];
    }

    void log_system_health_metrics() {
        lock_guard<mutex> lock(error_mutex);
        cout << "\n  System Health\n";
        cout << "  -------------\n";
        cout << "  Total errors logged: " << error_log.size() << endl;
        for (const auto& [service, count] : service_failure_counts) {
            cout << "  " << service << " failures: " << count << endl;
        }
    }
};

// Notification Manager
class NotificationManager {
private:
    vector<string> webhook_urls;
    vector<string> email_addresses;
    queue<Alert> notification_queue;
    mutex notification_mutex;
    condition_variable notification_cv;
    atomic<bool> running{false};
    thread notification_thread;

public:
    void configure_notification_channels() {
        const string webhook_url = get_environment_variable("ALERT_WEBHOOK_URL");
        if (!webhook_url.empty()) {
            webhook_urls.push_back(webhook_url);
        }

        const string alert_email = get_environment_variable("ALERT_EMAIL_TO");
        if (!alert_email.empty()) {
            email_addresses.push_back(alert_email);
        }
    }

    void start() {
        running = true;
        notification_thread = thread(&NotificationManager::notification_processor, this);
    }

    void stop() {
        running = false;
        notification_cv.notify_all();
        if (notification_thread.joinable()) {
            notification_thread.join();
        }
    }

    void queue_alert(const Alert& alert) {
        lock_guard<mutex> lock(notification_mutex);
        notification_queue.push(alert);
        notification_cv.notify_one();
    }

    void send_webhook_alert(const Alert& alert) {
        // Simulate webhook sending
        cout << "Webhook Alert: " << alert.message << endl;
    }

    void send_email_alert(const Alert& alert) {
        // Simulate email sending
        cout << "Email Alert: " << alert.message << endl;
    }

    void send_slack_notification(const Alert& alert) {
        // Simulate Slack notification
        cout << "Slack Alert: " << alert.message << endl;
    }

private:
    void notification_processor() {
        while (running) {
            unique_lock<mutex> lock(notification_mutex);
            notification_cv.wait(lock, [this] { return !notification_queue.empty() || !running; });
            
            while (!notification_queue.empty()) {
                Alert alert = notification_queue.front();
                notification_queue.pop();
                lock.unlock();
                
                // Send notifications based on severity
                if (alert.risk_level == "CRITICAL" || alert.risk_level == "HIGH") {
                    send_webhook_alert(alert);
                    send_email_alert(alert);
                    send_slack_notification(alert);
                } else {
                    send_slack_notification(alert);
                }
                
                lock.lock();
            }
        }
    }
};

// Helper function for libcurl to write response data into a string
size_t WriteCallback(void* contents, size_t size, size_t nmemb, string* s) {
    size_t newLength = size * nmemb;
    try {
        s->append((char*)contents, newLength);
    } catch(std::bad_alloc &e) {
        // handle memory problem
        return 0;
    }
    return newLength;
}

// Maps our symbols to CoinGecko API IDs
string get_coingecko_id(const string& symbol) {
    if (symbol == "USDT") return "tether";
    if (symbol == "USDC") return "usd-coin";
    if (symbol == "DAI") return "dai";
    if (symbol == "FRAX") return "frax";
    if (symbol == "BUSD") return "binance-usd";
    return ""; // Return empty if not found
}

// Maps our symbols to Ethereum contract addresses
string get_token_contract_address(const string& symbol) {
    if (symbol == "USDT") return "0xdAC17F958D2ee523a2206206994597C13D831ec7";
    if (symbol == "USDC") return "0xA0b86991c6218b36c1d19D4a2e9Eb0cE3606eB48";
    if (symbol == "DAI") return "0x6B175474E89094C44Da98b954EedeAC495271d0F";
    if (symbol == "FRAX") return "0x853d955aCEf822Db058eb8505911ED77F175b99e";
    if (symbol == "BUSD") return "0x4Fabb145d64652a948d72533023f6E7A623C7C53";
    return "";
}

// Enhanced Data Ingestion Manager
class DataIngestionManager {
private:
    atomic<bool> running{false};
    vector<thread> worker_threads;
    queue<string> api_request_queue;
    mutex queue_mutex;
    condition_variable queue_cv;
    ErrorHandler* error_handler;

public:
    function<void(const MarketData&)> on_market_data;
    function<void(const OnChainMetrics&)> on_onchain_data;
    function<void(const SentimentData&)> on_sentiment_data;
    function<void(const DeFiProtocolData&)> on_defi_data;
    function<void(const BridgeActivity&)> on_bridge_data;

    DataIngestionManager(ErrorHandler* eh) : error_handler(eh) {}

    void start() {
        running = true;
        worker_threads.emplace_back(&DataIngestionManager::price_feed_worker, this);
        worker_threads.emplace_back(&DataIngestionManager::onchain_worker, this);
        worker_threads.emplace_back(&DataIngestionManager::sentiment_worker, this);
        worker_threads.emplace_back(&DataIngestionManager::defi_worker, this);
        worker_threads.emplace_back(&DataIngestionManager::bridge_worker, this);
        worker_threads.emplace_back(&DataIngestionManager::websocket_worker, this);
    }

    void stop() {
        running = false;
        queue_cv.notify_all();
        for (auto& thread : worker_threads) {
            if (thread.joinable()) {
                thread.join();
            }
        }
    }

private:
    void price_feed_worker() {
        while (running) {
            if (error_handler->is_service_available("PriceFeed")) {
                try {
                    fetch_price_data();
                } catch (const exception& e) {
                    error_handler->handle_api_failure("PriceFeed", e.what());
                }
            }
            this_thread::sleep_for(seconds(1));
        }
    }

    void onchain_worker() {
        while (running) {
            if (error_handler->is_service_available("OnChain")) {
                try {
                    fetch_onchain_data();
                } catch (const exception& e) {
                    error_handler->handle_api_failure("OnChain", e.what());
                }
            }
            this_thread::sleep_for(seconds(5));
        }
    }

    void sentiment_worker() {
        while (running) {
            if (error_handler->is_service_available("Sentiment")) {
                try {
                    fetch_sentiment_data();
                } catch (const exception& e) {
                    error_handler->handle_api_failure("Sentiment", e.what());
                }
            }
            this_thread::sleep_for(seconds(30));
        }
    }

    void defi_worker() {
        while (running) {
            if (error_handler->is_service_available("DeFi")) {
                try {
                    fetch_defi_data();
                } catch (const exception& e) {
                    error_handler->handle_api_failure("DeFi", e.what());
                }
            }
            this_thread::sleep_for(seconds(10));
        }
    }

    void bridge_worker() {
        while (running) {
            if (error_handler->is_service_available("Bridge")) {
                try {
                    fetch_bridge_data();
                } catch (const exception& e) {
                    error_handler->handle_api_failure("Bridge", e.what());
                }
            }
            this_thread::sleep_for(seconds(15));
        }
    }

    void websocket_worker() {
        while (running) {
            try {
                process_websocket_data();
            } catch (const exception& e) {
                error_handler->handle_api_failure("WebSocket", e.what());
            }
            this_thread::sleep_for(milliseconds(100));
        }
    }

    void fetch_price_data() {
        vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
        for (const string& coin : stablecoins) {
            string coingecko_id = get_coingecko_id(coin);
            if (coingecko_id.empty()) continue;

            CURL* curl;
            CURLcode res;
            string readBuffer;

            curl = curl_easy_init();
            if(curl) {
                string url = "https://api.coingecko.com/api/v3/simple/price?ids=" + coingecko_id + "&vs_currencies=usd&include_24hr_vol=true";
                curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
                curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
                curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
                
                res = curl_easy_perform(curl);
                curl_easy_cleanup(curl);

                if(res != CURLE_OK) {
                    throw runtime_error("curl_easy_perform() failed: " + string(curl_easy_strerror(res)));
                }

                try {
                    json j = json::parse(readBuffer);
                    if (j.contains(coingecko_id)) {
                        MarketData data;
                        data.symbol = coin;
                        data.price = j[coingecko_id]["usd"];
                        data.volume = j[coingecko_id]["usd_24h_vol"];
                        data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
                        
                        // These are not provided by this specific API endpoint, so we'll keep them simulated for now
                        data.liquidity_depth = generate_realistic_liquidity();
                        data.volatility = generate_realistic_volatility();

                        if (on_market_data) {
                            on_market_data(data);
                        }
                    }
                } catch (json::parse_error& e) {
                    throw runtime_error("JSON parse error: " + string(e.what()));
                }
            }
        }
    }

    void fetch_onchain_data() {
        vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
        const string etherscan_api_key = get_environment_variable("ETHERSCAN_API_KEY");

        for (const string& coin : stablecoins) {
            string contract_address = get_token_contract_address(coin);
            if (contract_address.empty()) continue;

            if (etherscan_api_key.empty()) {
                OnChainMetrics metrics;
                metrics.symbol = coin;
                metrics.large_tx_volume = generate_realistic_large_tx_volume();
                metrics.whale_activity = generate_realistic_whale_activity();
                metrics.protocol_outflows = generate_realistic_protocol_outflows();
                metrics.reserve_ratio = generate_realistic_reserve_ratio();
                metrics.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();

                if (on_onchain_data) {
                    on_onchain_data(metrics);
                }
                continue;
            }

            CURL* curl;
            CURLcode res;
            string readBuffer;

            curl = curl_easy_init();
            if(curl) {
                string url = "https://api.etherscan.io/api?module=stats&action=tokensupply&contractaddress=" + contract_address + "&apikey=" + etherscan_api_key;
                curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
                curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
                curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
                
                res = curl_easy_perform(curl);
                curl_easy_cleanup(curl);

                if(res != CURLE_OK) {
                    throw runtime_error("curl_easy_perform() for on-chain data failed: " + string(curl_easy_strerror(res)));
                }

                try {
                    json j = json::parse(readBuffer);
                    if (j["status"] == "1") {
                        OnChainMetrics metrics;
                        metrics.symbol = coin;
                        // The result is a string, so we convert it to double. It has 18 decimal places.
                        double total_supply = stold(j["result"].get<string>()) / 1e18;
                        
                        // We are only getting total supply from this endpoint.
                        // Other metrics will remain simulated for now.
                        metrics.large_tx_volume = generate_realistic_large_tx_volume();
                        metrics.whale_activity = generate_realistic_whale_activity();
                        metrics.protocol_outflows = total_supply; // Using total supply as a proxy
                        metrics.reserve_ratio = generate_realistic_reserve_ratio();
                        metrics.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
                        
                        if (on_onchain_data) {
                            on_onchain_data(metrics);
                        }
                    }
                } catch (json::parse_error& e) {
                    throw runtime_error("On-chain JSON parse error: " + string(e.what()));
                }
            }
        }
    }

    void fetch_sentiment_data() {
        vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
        for (const string& coin : stablecoins) {
            SentimentData data;
            data.symbol = coin;
            data.twitter_sentiment = generate_realistic_sentiment();
            data.reddit_sentiment = generate_realistic_sentiment();
            data.news_sentiment = generate_realistic_sentiment();
            data.mention_volume = generate_realistic_mentions();
            data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
            
            if (on_sentiment_data) {
                on_sentiment_data(data);
            }
        }
    }

    void fetch_defi_data() {
        vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
        vector<string> protocols = {"Uniswap", "Curve", "Aave"};
        
        for (const string& coin : stablecoins) {
            for (const string& protocol : protocols) {
                DeFiProtocolData data;
                data.protocol_name = protocol;
                data.symbol = coin;
                data.tvl = generate_realistic_tvl();
                data.liquidity_depth = generate_realistic_liquidity();
                data.yield_rate = generate_realistic_yield();
                data.utilization_rate = generate_realistic_utilization();
                data.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
                
                if (on_defi_data) {
                    on_defi_data(data);
                }
            }
        }
    }

    void fetch_bridge_data() {
        vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
        for (const string& coin : stablecoins) {
            BridgeActivity activity;
            activity.bridge_name = "Polygon";
            activity.from_chain = "Ethereum";
            activity.to_chain = "Polygon";
            activity.symbol = coin;
            activity.volume = generate_realistic_bridge_volume();
            activity.transaction_count = generate_realistic_tx_count();
            activity.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
            
            if (on_bridge_data) {
                on_bridge_data(activity);
            }
        }
    }

    void process_websocket_data() {
        // Simulate WebSocket data processing
    }

    // Data generation functions (same as before but with additional ones)
    double generate_realistic_price(const string& coin) {
        static random_device rd;
        static mt19937 gen(rd());
        static normal_distribution<> dis(1.0, 0.002);
        double price = dis(gen);
        return max(0.98, min(1.02, price));
    }

    double generate_realistic_volume() {
        static random_device rd;
        static mt19937 gen(rd());
        static lognormal_distribution<> dis(13.0, 0.5);
        return dis(gen);
    }

    double generate_realistic_liquidity() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(0.0001);
        return 1000000 + dis(gen);
    }

    double generate_realistic_volatility() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(100.0);
        return dis(gen);
    }

    double generate_realistic_large_tx_volume() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(0.00001);
        return 100000 + dis(gen);
    }

    double generate_realistic_whale_activity() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(0.1);
        return dis(gen);
    }

    double generate_realistic_protocol_outflows() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(0.00001);
        return 50000 + dis(gen);
    }

    double generate_realistic_reserve_ratio() {
        static random_device rd;
        static mt19937 gen(rd());
        static normal_distribution<> dis(1.0, 0.01);
        return max(0.95, min(1.05, dis(gen)));
    }

    double generate_realistic_sentiment() {
        static random_device rd;
        static mt19937 gen(rd());
        static normal_distribution<> dis(0.0, 0.3);
        return max(-1.0, min(1.0, dis(gen)));
    }

    int generate_realistic_mentions() {
        static random_device rd;
        static mt19937 gen(rd());
        static poisson_distribution<> dis(100);
        return dis(gen);
    }

    double generate_realistic_tvl() {
        static random_device rd;
        static mt19937 gen(rd());
        static lognormal_distribution<> dis(18.0, 0.5);
        return dis(gen);
    }

    double generate_realistic_yield() {
        static random_device rd;
        static mt19937 gen(rd());
        static gamma_distribution<> dis(2.0, 0.02);
        return dis(gen);
    }

    double generate_realistic_utilization() {
        return sample_beta_distribution(2.0, 3.0);
    }

    double generate_realistic_bridge_volume() {
        static random_device rd;
        static mt19937 gen(rd());
        static exponential_distribution<> dis(0.0001);
        return 100000 + dis(gen);
    }

    int generate_realistic_tx_count() {
        static random_device rd;
        static mt19937 gen(rd());
        static poisson_distribution<> dis(50);
        return dis(gen);
    }
};

// Enhanced Alert Manager
class AlertManager {
private:
    queue<Alert> alert_queue;
    mutex alert_mutex;
    condition_variable alert_cv;
    atomic<bool> running{false};
    thread alert_thread;
    NotificationManager* notification_manager;
    SystemConfig config;

public:
    function<void(const Alert&)> on_alert;

    AlertManager(NotificationManager* nm, const SystemConfig& cfg) 
        : notification_manager(nm), config(cfg) {}

    void start() {
        running = true;
        alert_thread = thread(&AlertManager::alert_processor, this);
    }

    void stop() {
        running = false;
        alert_cv.notify_all();
        if (alert_thread.joinable()) {
            alert_thread.join();
        }
    }

    void generate_alert(const RiskScore& risk_score) {
        double threshold = 0.0;
        if (risk_score.risk_level == "LOW") threshold = config.low_risk_threshold;
        else if (risk_score.risk_level == "MEDIUM") threshold = config.medium_risk_threshold;
        else if (risk_score.risk_level == "HIGH") threshold = config.high_risk_threshold;
        else if (risk_score.risk_level == "CRITICAL") threshold = config.critical_risk_threshold;

        if (risk_score.probability >= threshold) {
            Alert alert;
            alert.symbol = risk_score.symbol;
            alert.risk_level = risk_score.risk_level;
            alert.probability = risk_score.probability;
            alert.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
            alert.triggers = risk_score.trigger_factors;

            stringstream ss;
            ss << "Risk Level: " << risk_score.risk_level << " | ";
            ss << "Symbol: " << risk_score.symbol << " | ";
            ss << "Probability: " << fixed << setprecision(2) << risk_score.probability * 100 << "% | ";
            ss << "Contributing Factors: ";
            for(size_t i = 0; i < risk_score.trigger_factors.size(); ++i) {
                ss << risk_score.trigger_factors[i] << (i == risk_score.trigger_factors.size() - 1 ? "" : ", ");
            }
            alert.message = ss.str();

            if (risk_score.risk_level == "CRITICAL") {
                alert.message = "🚨 CRITICAL: Imminent depeg risk detected for " + risk_score.symbol + ". " + alert.message;
            } else if (risk_score.risk_level == "HIGH") {
                alert.message = "⚠️ HIGH: Elevated depeg risk for " + risk_score.symbol + ". " + alert.message;
            } else if (risk_score.risk_level == "MEDIUM") {
                alert.message = "⚡ MEDIUM: Moderate depeg risk for " + risk_score.symbol + ". " + alert.message;
            } else {
                alert.message = "ℹ️ LOW: Minor depeg indicators for " + risk_score.symbol + ". " + alert.message;
            }

            lock_guard<mutex> lock(alert_mutex);
            alert_queue.push(alert);
            alert_cv.notify_one();
        }
    }

private:
    void alert_processor() {
        while (running) {
            unique_lock<mutex> lock(alert_mutex);
            alert_cv.wait(lock, [this] { return !alert_queue.empty() || !running; });
            
            while (!alert_queue.empty()) {
                Alert alert = alert_queue.front();
                alert_queue.pop();
                lock.unlock();
                
                if (on_alert) {
                    on_alert(alert);
                }
                
                // Queue for external notifications
                if (notification_manager) {
                    notification_manager->queue_alert(alert);
                }
                
                lock.lock();
            }
        }
    }
};

// Complete Stablecoin Monitoring System
class StablecoinDepegMonitor {
private:
    // Configuration
    SystemConfig config;
    
    // Data storage
    unordered_map<string, CircularBuffer<MarketData>> market_data_buffers;
    unordered_map<string, CircularBuffer<OnChainMetrics>> onchain_data_buffers;
    unordered_map<string, CircularBuffer<SentimentData>> sentiment_data_buffers;
    unordered_map<string, CircularBuffer<DeFiProtocolData>> defi_data_buffers;
    unordered_map<string, CircularBuffer<BridgeActivity>> bridge_data_buffers;
    
    // Core components
    unique_ptr<HistoricalDataManager> data_manager;
    unique_ptr<HistoricalPatternAnalyzer> pattern_analyzer;
    unique_ptr<SentimentAnalyzer> sentiment_analyzer;
    unique_ptr<DeFiProtocolMonitor> defi_monitor;
    unique_ptr<BridgeMonitor> bridge_monitor;
    unique_ptr<DataIngestionManager> data_ingestion;
    unique_ptr<AlertManager> alert_manager;
    unique_ptr<NotificationManager> notification_manager;
    unique_ptr<ErrorHandler> error_handler;
    unique_ptr<PerformanceTracker> performance_tracker;
    
    // Analysis components
    FeatureEngineer feature_engineer;
    unique_ptr<AdvancedMLPredictor> predictor;
    
    // System state
    atomic<bool> running{false};
    thread monitoring_thread;
    
    // Performance metrics
    atomic<long long> processed_data_points{0};
    atomic<long long> alerts_generated{0};
    high_resolution_clock::time_point start_time;

public:
    StablecoinDepegMonitor() {
        // Initialize configuration
        config = SystemConfig();
        
        // Initialize all components
        error_handler = make_unique<ErrorHandler>();
        data_manager = make_unique<HistoricalDataManager>();
        pattern_analyzer = make_unique<HistoricalPatternAnalyzer>(data_manager.get());
        sentiment_analyzer = make_unique<SentimentAnalyzer>();
        defi_monitor = make_unique<DeFiProtocolMonitor>();
        bridge_monitor = make_unique<BridgeMonitor>();
        notification_manager = make_unique<NotificationManager>();
        alert_manager = make_unique<AlertManager>(notification_manager.get(), config);
        data_ingestion = make_unique<DataIngestionManager>(error_handler.get());
        performance_tracker = make_unique<PerformanceTracker>();
        predictor = make_unique<AdvancedMLPredictor>(config);
        
        // Initialize buffers for each stablecoin
        vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
        for (const string& coin : stablecoins) {
            market_data_buffers[coin] = CircularBuffer<MarketData>(MAX_HISTORICAL_POINTS);
            onchain_data_buffers[coin] = CircularBuffer<OnChainMetrics>(MAX_HISTORICAL_POINTS);
            sentiment_data_buffers[coin] = CircularBuffer<SentimentData>(1000);
            defi_data_buffers[coin] = CircularBuffer<DeFiProtocolData>(1000);
            bridge_data_buffers[coin] = CircularBuffer<BridgeActivity>(1000);
        }
        
        // Set up data ingestion callbacks
        data_ingestion->on_market_data = [this](const MarketData& data) {
            process_market_data(data);
        };
        data_ingestion->on_onchain_data = [this](const OnChainMetrics& data) {
            process_onchain_data(data);
        };
        data_ingestion->on_sentiment_data = [this](const SentimentData& data) {
            process_sentiment_data(data);
        };
        data_ingestion->on_defi_data = [this](const DeFiProtocolData& data) {
            process_defi_data(data);
        };
        data_ingestion->on_bridge_data = [this](const BridgeActivity& data) {
            process_bridge_data(data);
        };
        
        // Set up alert callback
        alert_manager->on_alert = [this](const Alert& alert) {
            handle_alert(alert);
        };
        
        // Configure notifications
        notification_manager->configure_notification_channels();
    }

    void start() {
        cout << "Starting Stablecoin Depeg Monitor..." << endl;
        running = true;
        start_time = high_resolution_clock::now();
        
        data_ingestion->start();
        alert_manager->start();
        notification_manager->start();
        
        monitoring_thread = thread(&StablecoinDepegMonitor::monitoring_loop, this);
        cout << "Monitor started successfully" << endl;
    }

    void stop() {
        cout << "Stopping Stablecoin Depeg Monitor..." << endl;
        running = false;
        
        data_ingestion->stop();
        alert_manager->stop();
        notification_manager->stop();
        
        if (monitoring_thread.joinable()) {
            monitoring_thread.join();
        }
        
        print_performance_metrics();
        cout << "Monitor stopped successfully" << endl;
    }

private:
    void process_market_data(const MarketData& data) {
        market_data_buffers[data.symbol].push(data);
        data_manager->store_market_data(data);
        processed_data_points++;
    }

    void process_onchain_data(const OnChainMetrics& data) {
        onchain_data_buffers[data.symbol].push(data);
        processed_data_points++;
    }

    void process_sentiment_data(const SentimentData& data) {
        sentiment_data_buffers[data.symbol].push(data);
        data_manager->store_sentiment_data(data);
        processed_data_points++;
    }

    void process_defi_data(const DeFiProtocolData& data) {
        defi_data_buffers[data.symbol].push(data);
        processed_data_points++;
    }

    void process_bridge_data(const BridgeActivity& data) {
        bridge_data_buffers[data.symbol].push(data);
        processed_data_points++;
    }

    void handle_alert(const Alert& alert) {
        cout << "ALERT: " << alert.message << endl;
        alerts_generated++;
    }

    void monitoring_loop() {
        while (running) {
            vector<string> stablecoins = {"USDT", "USDC", "DAI", "FRAX", "BUSD"};
            for (const string& coin : stablecoins) {
                auto market_data = market_data_buffers[coin].get_recent(3600 * 24);
                auto onchain_data = onchain_data_buffers[coin].get_recent(100);
                
                if (market_data.empty()) continue;

                double sentiment_score = sentiment_analyzer->calculate_composite_sentiment(coin);
                double defi_risk = defi_monitor->calculate_protocol_risk_score(coin);
                double bridge_risk = bridge_monitor->calculate_bridge_risk_factor(coin);
                
                auto features = feature_engineer.calculate_features(market_data, onchain_data, sentiment_score, defi_risk, bridge_risk);
                
                double pattern_sim = pattern_analyzer->calculate_pattern_similarity(coin, features);
                features.pattern_similarity = pattern_sim;

                double probability = predictor->predict_depeg_probability(features);
                string risk_level = predictor->get_risk_level(probability);

                RiskScore score;
                score.symbol = coin;
                score.probability = probability;
                score.confidence = 0.85; // Example confidence
                score.risk_level = risk_level;
                score.timestamp = duration_cast<nanoseconds>(system_clock::now().time_since_epoch()).count();
                // Add trigger factors based on feature values
                if(features.price_deviation > 0.002) score.trigger_factors.push_back("Price Deviation");
                if(features.volatility_1h > 0.01) score.trigger_factors.push_back("High Volatility");

                alert_manager->generate_alert(score);
                performance_tracker->record_prediction(coin, probability);
            }
            this_thread::sleep_for(seconds(2));
        }
    }

    void print_performance_metrics()
    {
        using namespace std::chrono;

        auto now      = high_resolution_clock::now();
        auto elapsed  = duration_cast<seconds>(now - start_time);

        cout << '\n'
             << "  FINAL PERFORMANCE METRICS\n"
             << "──────────────────────────────────────────────\n"
             << "  Total run-time           : " << elapsed.count() << " s\n"
             << "  Data points processed    : " << processed_data_points.load() << '\n'
             << "  Alerts generated         : " << alerts_generated.load()   << '\n'
             << "  Avg processing rate      : "
             << (elapsed.count() ? processed_data_points.load() / elapsed.count()
                                 : 0)
             << " pts / sec\n";

        // System-health + model accuracy
        error_handler     ->log_system_health_metrics();
        performance_tracker->generate_performance_report();

        cout << "\n  Buffer utilisation\n";
        for (const auto& [sym, buf] : market_data_buffers)
            cout << "    " << sym << " : "
                 << buf.get_size() << " market-data rows cached\n";

        cout << "──────────────────────────────────────────────\n\n";
    }

};  // ── end of class StablecoinDepegMonitor ───────────────────────────────



//==========================================================================
//  ──  MAIN  ──
//==========================================================================
int main()
{
    cout << "Enhanced Stablecoin Depeg Prediction System\n"
         << "================================================\n";

    try
    {
        StablecoinDepegMonitor monitor;
        monitor.start();

        cout << "Press <ENTER> to terminate …\n";
        cin.get();                // block until user hits Enter

        monitor.stop();
    }
    catch (const std::exception& ex)
    {
        cerr << "Fatal error: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }

    cout << "System shut-down complete\n";
    return EXIT_SUCCESS;
}
