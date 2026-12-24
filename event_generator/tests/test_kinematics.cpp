// test_kinematics.cpp
//
// Checks the pT distributions of each process: that the mean is in a sensible
// range, and that values do not stack up at a cutoff. Such mistakes still give
// valid-looking events, so the smoke test alone does not notice them.
//
// The ranges are wide compared to the statistical error of these samples
// (well under 1 GeV), so a failure means that a distribution changed.

#include "event_generator.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

constexpr int EVENTS_PER_PROCESS = 20000;

bool is_jet(const lhc::Particle& p) {
    return p.pdg_id == lhc::pdg::GLUON || p.pdg_id == lhc::pdg::BOTTOM;
}

bool is_fake_muon(const lhc::Particle& p) {
    return std::abs(p.pdg_id) == lhc::pdg::MUON && !p.is_isolated;
}

bool is_pileup(const lhc::Particle& p) {
    return std::abs(p.pdg_id) == lhc::pdg::PION_PLUS || std::abs(p.pdg_id) == lhc::pdg::KAON_PLUS;
}

// Generates events of one process and returns the pT [GeV] of the selected particles.
std::vector<double> sample_pt(lhc::Event (lhc::EventGenerator::*process)(),
                              bool (*select)(const lhc::Particle&)) {
    lhc::EventGenerator gen(1, 2026);
    std::vector<double> pts;
    for (int i = 0; i < EVENTS_PER_PROCESS; ++i) {
        for (const auto& p : (gen.*process)().particles) {
            if (select(p)) pts.push_back(p.pt);
        }
    }
    return pts;
}

bool check(const char* name, const char* quantity, double value, double low, double high) {
    bool ok = value >= low && value <= high;
    std::printf("%-4s %-14s %-24s = %8.3f, expected %g to %g\n",
                ok ? "ok" : "FAIL", name, quantity, value, low, high);
    return ok;
}

bool check_mean(const char* name, const std::vector<double>& pts, double low, double high) {
    double sum = 0;
    for (double pt : pts) sum += pt;
    return check(name, "mean pT [GeV]", pts.empty() ? 0.0 : sum / pts.size(), low, high);
}

bool check_share_above(const char* name, const std::vector<double>& pts, double cut,
                       double low, double high) {
    auto above = std::count_if(pts.begin(), pts.end(), [cut](double pt) { return pt > cut; });
    char quantity[32];
    std::snprintf(quantity, sizeof quantity, "%% above %g GeV", cut);
    return check(name, quantity, pts.empty() ? 0.0 : 100.0 * above / pts.size(), low, high);
}

// In a smooth distribution the largest value appears once. A clamped one
// repeats its limit many times.
bool check_no_stacking(const char* name, const std::vector<double>& pts) {
    double max = pts.empty() ? 0.0 : *std::max_element(pts.begin(), pts.end());
    auto repeats = std::count(pts.begin(), pts.end(), max);
    return check(name, "particles at maximum pT", static_cast<double>(repeats), 1, 1);
}

} // namespace

int main() {
    using Gen = lhc::EventGenerator;
    bool ok = true;

    auto qcd_jets = sample_pt(&Gen::generate_qcd_background, is_jet);
    ok &= check_mean("QCD jets", qcd_jets, 28, 32);
    // For pT^-4 from 20 GeV, (20/40)^3 = 12.5% of jets are above 40 GeV and
    // (20/120)^3 = 0.46% are above 120 GeV. For pT^-5 it is 6.3% and 0.08%.
    ok &= check_share_above("QCD jets", qcd_jets, 40, 11.5, 13.5);
    ok &= check_share_above("QCD jets", qcd_jets, 120, 0.35, 0.60);
    ok &= check_no_stacking("QCD jets", qcd_jets);

    ok &= check_mean("Z jets",         sample_pt(&Gen::generate_z_to_mumu,      is_jet),       45, 62);
    ok &= check_mean("ttbar jets",     sample_pt(&Gen::generate_ttbar,          is_jet),       85, 110);
    ok &= check_mean("QCD fake muons", sample_pt(&Gen::generate_qcd_background, is_fake_muon), 16, 24);

    auto pileup = sample_pt(&Gen::generate_qcd_background, is_pileup);
    ok &= check_mean("pileup", pileup, 0.8, 1.2);
    ok &= check_no_stacking("pileup", pileup);

    return ok ? 0 : 1;
}
