#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "anltk/anltk.hpp"
#include "fast.h"

namespace py = pybind11;

PYBIND11_MODULE(anltk_pybind, m) {
  {
    // clang-format off
        py::enum_<anltk::CharMapping>(m, "CharMapping")
            .value("AR2BW", anltk::CharMapping::AR2BW)
            .value("BW2AR", anltk::CharMapping::BW2AR)
            .value("AR2SBW", anltk::CharMapping::AR2SBW)
            .value("SBW2AR", anltk::CharMapping::SBW2AR)
            .export_values();
    // clang-format on

    // The other text functions are in fast.cpp.
    m.def("is_valid_kalima", anltk::is_valid_kalima, py::arg("word"));
    if (!add_fast_functions(m.ptr())) {
      throw py::error_already_set();
    }

    py::class_<anltk::NoiseGenerator>(m, "NoiseGenerator")
        .def(py::init<>())
        .def("set_seed", &anltk::NoiseGenerator::set_seed, py::arg("seed"))
        .def("insert_random_chars", &anltk::NoiseGenerator::insert_random_chars,
             py::arg("input"), py::arg("n") = 1)
        .def("swap_adjacent_chars", &anltk::NoiseGenerator::swap_adjacent_chars,
             py::arg("input"), py::arg("n") = 1)
        .def("remove_random_chars", &anltk::NoiseGenerator::remove_random_chars,
             py::arg("input"), py::arg("n") = 1)
        .def("replace_random_chars",
             &anltk::NoiseGenerator::replace_random_chars, py::arg("input"),
             py::arg("n") = 1)
        .def("join_random_words", &anltk::NoiseGenerator::join_random_words,
             py::arg("input"), py::arg("n") = 1)
        .def("swap_random_words", &anltk::NoiseGenerator::swap_random_words,
             py::arg("input"), py::arg("n") = 1);
  }

  {
    py::module constants_m = m.def_submodule("constants");

    constants_m.attr("HAMZA") = anltk::HAMZA;
    constants_m.attr("ALEF_MADDA") = anltk::ALEF_MADDA;
    constants_m.attr("ALEF_HAMZA_ABOVE") = anltk::ALEF_HAMZA_ABOVE;
    constants_m.attr("WAW_HAMZA_ABOVE") = anltk::WAW_HAMZA_ABOVE;
    constants_m.attr("ALEF_HAMZA_BELOW") = anltk::ALEF_HAMZA_BELOW;
    constants_m.attr("YEH_HAMZA_ABOVE") = anltk::YEH_HAMZA_ABOVE;
    constants_m.attr("ALEF_NO_HAMZA") = anltk::ALEF_NO_HAMZA;
    constants_m.attr("BEH") = anltk::BEH;
    constants_m.attr("TEH_MARBOOTA") = anltk::TEH_MARBOOTA;
    constants_m.attr("TEH") = anltk::TEH;
    constants_m.attr("THEH") = anltk::THEH;
    constants_m.attr("JEEM") = anltk::JEEM;
    constants_m.attr("HAH") = anltk::HAH;
    constants_m.attr("KHAH") = anltk::KHAH;
    constants_m.attr("DAL") = anltk::DAL;
    constants_m.attr("THAL") = anltk::THAL;
    constants_m.attr("REH") = anltk::REH;
    constants_m.attr("ZAIN") = anltk::ZAIN;
    constants_m.attr("SEEN") = anltk::SEEN;
    constants_m.attr("SHEEN") = anltk::SHEEN;
    constants_m.attr("SAD") = anltk::SAD;
    constants_m.attr("DAD") = anltk::DAD;
    constants_m.attr("TAH") = anltk::TAH;
    constants_m.attr("ZAH") = anltk::ZAH;
    constants_m.attr("AIN") = anltk::AIN;
    constants_m.attr("GHAIN") = anltk::GHAIN;
    constants_m.attr("FEH") = anltk::FEH;
    constants_m.attr("QAF") = anltk::QAF;
    constants_m.attr("KAF") = anltk::KAF;
    constants_m.attr("LAM") = anltk::LAM;
    constants_m.attr("MEEM") = anltk::MEEM;
    constants_m.attr("NOON") = anltk::NOON;
    constants_m.attr("HEH") = anltk::HEH;
    constants_m.attr("WAW") = anltk::WAW;
    constants_m.attr("ALEF_MAQSURA") = anltk::ALEF_MAQSURA;
    constants_m.attr("YEH") = anltk::YEH;
    constants_m.attr("ALEF_WASLA") = anltk::ALEF_WASLA;
    constants_m.attr("PEH") = anltk::PEH;
    constants_m.attr("TCHEH") = anltk::TCHEH;
    constants_m.attr("VEH") = anltk::VEH;
    constants_m.attr("GAF") = anltk::GAF;
    constants_m.attr("TATWEEL") = anltk::TATWEEL;
    constants_m.attr("FATHATAN") = anltk::FATHATAN;
    constants_m.attr("DAMMATAN") = anltk::DAMMATAN;
    constants_m.attr("KASRATAN") = anltk::KASRATAN;
    constants_m.attr("FATHA") = anltk::FATHA;
    constants_m.attr("DAMMA") = anltk::DAMMA;
    constants_m.attr("KASRA") = anltk::KASRA;
    constants_m.attr("SHADDA") = anltk::SHADDA;
    constants_m.attr("SUKUN") = anltk::SUKUN;
    constants_m.attr("FASLA") = anltk::FASLA;
    constants_m.attr("QUESTION_MARK") = anltk::QUESTION_MARK;
    constants_m.attr("FASLA_MANKOOTA") = anltk::FASLA_MANKOOTA;
    constants_m.attr("NOKTATAN") = anltk::NOKTATAN;
    constants_m.attr("NESBA") = anltk::NESBA;
    constants_m.attr("TA3AJJOB") = anltk::TA3AJJOB;
    constants_m.attr("KAWS_MAFTOOH") = anltk::KAWS_MAFTOOH;
    constants_m.attr("KAWS_MAKFOOL") = anltk::KAWS_MAKFOOL;
    constants_m.attr("DARB") = anltk::DARB;
    constants_m.attr("JAM3") = anltk::JAM3;
    constants_m.attr("KESMA") = anltk::KESMA;
    constants_m.attr("TAR7") = anltk::TAR7;
    constants_m.attr("YOSAWI") = anltk::YOSAWI;
    constants_m.attr("NOQTA") = anltk::NOQTA;
    constants_m.attr("SEFR") = anltk::SEFR;
    constants_m.attr("WAHED") = anltk::WAHED;
    constants_m.attr("ETHNAN") = anltk::ETHNAN;
    constants_m.attr("THALATHA") = anltk::THALATHA;
    constants_m.attr("ARBA3A") = anltk::ARBA3A;
    constants_m.attr("KHAMSA") = anltk::KHAMSA;
    constants_m.attr("SETTA") = anltk::SETTA;
    constants_m.attr("SAB3A") = anltk::SAB3A;
    constants_m.attr("THAMANEYA") = anltk::THAMANEYA;
    constants_m.attr("TES3A") = anltk::TES3A;
    constants_m.attr("SMALL_ALEF") = anltk::SMALL_ALEF;
    constants_m.attr("SMALL_WAW") = anltk::SMALL_WAW;
    constants_m.attr("SMALL_YEH") = anltk::SMALL_YEH;

    constants_m.attr("HARAKAT") = anltk::tashkeel_list_;
    constants_m.attr("ARQAM") = anltk::arqam_;
    constants_m.attr("ALPHABET") = anltk::alphabet_;
    constants_m.attr("QAMARI") = anltk::qamari_;
    constants_m.attr("SHAMSI") = anltk::shmasi_;
    // extern const std::array<char_t, 9> tashkeel_list_;
    // extern const std::array<char_t, 3> small_list_;
    // extern const std::array<char_t, 10> digits_;
  }
}
