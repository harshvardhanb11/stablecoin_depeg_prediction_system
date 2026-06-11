#include "core/advanced_predictor.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

AdvancedMLPredictor::AdvancedMLPredictor()
    : feature_weights_{
          0.12, 0.10, 0.08, 0.06, 0.08, 0.07,
          0.06, 0.05, 0.03, 0.02, 0.05, 0.05,
          0.05, 0.04, 0.05, 0.06, 0.04, 0.06
      },
      ensemble_weights_{
          {0.90, 0.70, 0.60, 0.40, 0.30, 0.20, 0.40, 0.30, 0.20,
           0.15, 0.50, 0.40, 0.35, 0.50, 0.25, 0.30, 0.25, 0.45},
          {0.75, 0.80, 0.65, 0.50, 0.45, 0.30, 0.35, 0.35, 0.25,
           0.20, 0.35, 0.45, 0.40, 0.45, 0.35, 0.25, 0.30, 0.50},
          {1.00, 0.55, 0.50, 0.35, 0.25, 0.20, 0.45, 0.25, 0.20,
           0.15, 0.40, 0.30, 0.30, 0.40, 0.30, 0.35, 0.35, 0.40}
      },
      ensemble_biases_{-0.55, -0.50, -0.60}
{
}

PredictionResult AdvancedMLPredictor::predict(const FeatureVector& features) const
{
    const std::vector<double> values = features.as_vector();

    double weighted_score = 0.0;
    for (std::size_t i = 0; i < values.size() && i < feature_weights_.size(); ++i) {
        weighted_score += values[i] * feature_weights_[i];
    }

    double ensemble_total = 0.0;
    for (std::size_t model = 0; model < ensemble_weights_.size(); ++model) {
        double raw = ensemble_biases_[model];
        for (std::size_t i = 0; i < values.size() && i < ensemble_weights_[model].size(); ++i) {
            raw += values[i] * ensemble_weights_[model][i];
        }
        ensemble_total += sigmoid(raw);
    }

    const double ensemble_score = ensemble_total / static_cast<double>(ensemble_weights_.size());
    const double probability = classify_probability((weighted_score + ensemble_score) / 2.0);

    PredictionResult result;
    result.probability = probability;
    result.confidence = std::min(1.0, 0.55 + std::abs(probability - 0.5));
    result.risk_level = risk_level(probability);
    return result;
}

void AdvancedMLPredictor::update_model_weights(const FeatureVector& features, bool actual_depeg)
{
    const PredictionResult result = predict(features);
    const double target = actual_depeg ? 1.0 : 0.0;
    const double error = target - result.probability;
    const double learning_rate = 0.01;
    const std::vector<double> values = features.as_vector();

    for (std::size_t i = 0; i < feature_weights_.size() && i < values.size(); ++i) {
        feature_weights_[i] = std::max(0.0, feature_weights_[i] + learning_rate * error * values[i]);
    }
}

double AdvancedMLPredictor::sigmoid(double value)
{
    return 1.0 / (1.0 + std::exp(-value));
}

double AdvancedMLPredictor::classify_probability(double score)
{
    return std::max(0.0, std::min(1.0, score));
}

std::string AdvancedMLPredictor::risk_level(double probability)
{
    if (probability >= 0.85) {
        return "CRITICAL";
    }
    if (probability >= 0.70) {
        return "HIGH";
    }
    if (probability >= 0.50) {
        return "MEDIUM";
    }
    return "LOW";
}
