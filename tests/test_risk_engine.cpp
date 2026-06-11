#include "core/risk_engine.hpp"

#include <stdexcept>

namespace {

void expect(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

void run_risk_engine_tests()
{
    {
        RiskEngine engine(0.30);
        const RiskAssessment assessment = engine.assess({PricePoint(1.0, 100.0, 10.0)});

        expect(assessment.score < 0.30, "at-peg stablecoin should remain below alert threshold");
        expect(assessment.level == RiskLevel::Low, "at-peg stablecoin should be low risk");
    }

    {
        RiskEngine engine(0.30);
        const RiskAssessment assessment = engine.assess({
            PricePoint(1.0, 100.0, 10.0),
            PricePoint(0.94, 100.0, 1.0)
        });

        expect(assessment.score >= 0.55, "large peg move should produce high risk");
        expect(!assessment.reasons.empty(), "high-risk assessment should include reasons");
    }
}
