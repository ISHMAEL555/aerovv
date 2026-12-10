#include "plant.hpp"

#include <cmath>

#include "airframe.hpp"

namespace aerovv::sim {

namespace af = airframe;

double stall_blend(double alpha) {
    const double a = std::exp(-af::kStallBlendM * (alpha - af::kStallAlpha0));
    const double b = std::exp(af::kStallBlendM * (alpha + af::kStallAlpha0));
    return (1.0 + a + b) / ((1.0 + a) * (1.0 + b));
}

double lift_coefficient(double alpha, double q, double de) {
    const double sigma = stall_blend(alpha);
    const double linear = af::kCL0 + af::kCLalpha * alpha;
    const double sign = (alpha >= 0.0) ? 1.0 : -1.0;
    const double flat_plate = 2.0 * sign * std::sin(alpha) * std::sin(alpha) * std::cos(alpha);
    const double cl_alpha = (1.0 - sigma) * linear + sigma * flat_plate;
    return cl_alpha + af::kCLq * af::kChord / (2.0 * af::kV) * q + af::kCLde * de;
}

double moment_coefficient(double alpha, double q, double de) {
    return af::kCm0 + af::kCmalpha * alpha + af::kCmq * af::kChord / (2.0 * af::kV) * q
           + af::kCmde * de;
}

PlantState plant_derivative(const PlantState& x, double de) {
    const double lift = af::kQbar * af::kS * lift_coefficient(x.alpha, x.q, de);
    const double moment = af::kQbar * af::kS * af::kChord * moment_coefficient(x.alpha, x.q, de);
    const double gamma = x.theta - x.alpha;
    const double gamma_dot = (lift - af::kMass * af::kG * std::cos(gamma)) / (af::kMass * af::kV);
    return PlantState{x.q - gamma_dot, moment / af::kJy, x.q};
}

Trim compute_trim() {
    const double cl_req = af::kMass * af::kG / (af::kQbar * af::kS);
    const double det = af::kCLalpha * af::kCmde - af::kCLde * af::kCmalpha;
    const double rhs_l = cl_req - af::kCL0;
    const double rhs_m = -af::kCm0;
    const double alpha = (rhs_l * af::kCmde - af::kCLde * rhs_m) / det;
    const double de = (af::kCLalpha * rhs_m - af::kCmalpha * rhs_l) / det;
    return Trim{alpha, de};
}

}  // namespace aerovv::sim
