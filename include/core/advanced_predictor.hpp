#pragma once

#include "core/feature_engineer.hpp"

#include <string>
#include <vector>

struct PredictionResult {
    double probability = 0.0;
    double confidence = 0.0;
    std::string risk_level = "LOW";
};

class AdvancedMLPredictor {
public:
    AdvancedMLPredictor();

    PredictionResult predict(const FeatureVector& features) const;
    void update_model_weights(const FeatureVector& features, bool actual_depeg);

private:
    std::vector<double> feature_weights_;
    std::vector<std::vector<double>> ensemble_weights_;
    std::vector<double> ensemble_biases_;

    static double sigmoid(double value);
    static double classify_probability(double score);
    static std::string risk_level(double probability);
};
