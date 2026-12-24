// test_kinematics.cpp
//
// Checks that the mean pT of jets and fake muons stays in a sensible range
// for each process. A wrong scale factor on a pT distribution still gives
// valid-looking events, so the smoke test alone does not notice it.
//
// The ranges are wide compared to the statistical error of these samples
// (well under 1 GeV), so a failure means that a distribution changed.

#include "event_generator.h"

#include <cstdio>
#include <cstdlib>

namespace {

constexpr int EVENTS_PER_PROCESS = 20000;

bool is_jet(const lhc::Particle& p) {
    return p.pdg_id == lhc::pdg::GLUON || p.pdg_id == lhc::pdg::BOTTOM;
}

bool is_fake_muon(const lhc::Particle& p) {
    return std::abs(p.pdg_id) == lhc::pdg::MUON && !p.is_isolated;
}

// Generates a sample and checks the mean pT [GeV] of the selected particles.
bool check_mean_pt(const char* name, lhc::Event (lhc::EventGenerator::*process)(),
                   bool (*select)(const lhc::Particle&), double low, double high) {
    lhc::EventGenerator gen(1, 2026);
    double sum = 0;
    long count = 0;
    for (int i = 0; i < EVENTS_PER_PROCESS; ++i) {
        for (const auto& p : (gen.*process)().particles) {
            if (select(p)) { sum += p.pt; ++count; }
        }
    }
    double mean = count > 0 ? sum / count : 0.0;
    bool ok = mean > low && mean < high;
    std::printf("%-4s %-16s mean pT = %6.1f GeV, expected %.0f-%.0f (%ld particles)\n",
                ok ? "ok" : "FAIL", name, mean, low, high, count);
    return ok;
}

} // namespace

int main() {
    using Gen = lhc::EventGenerator;
    bool ok = true;
    ok &= check_mean_pt("QCD jets",       &Gen::generate_qcd_background, is_jet,       22, 32);
    ok &= check_mean_pt("Z jets",         &Gen::generate_z_to_mumu,      is_jet,       45, 62);
    ok &= check_mean_pt("ttbar jets",     &Gen::generate_ttbar,          is_jet,       85, 110);
    ok &= check_mean_pt("QCD fake muons", &Gen::generate_qcd_background, is_fake_muon, 16, 24);
    return ok ? 0 : 1;
}
