// Copyright 2026 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "VideoCommon/RommMenuUI.h"

#include <array>

#include <fmt/format.h>

#include <imgui.h>

#include "Common/Config/Config.h"
#include "Core/Config/MainSettings.h"

std::unique_ptr<RommMenuUI> g_romm_menu_ui;

namespace
{
// Mittig und schmal: am Fernseher wird aus zwei Metern gelesen, und der
// Rand eines Bildschirms ist dort oft abgeschnitten.
constexpr float FENSTER_BREITE = 260.0f;
constexpr std::array<const char*, 5> EINTRAEGE = {
    "Leiser",
    "Lauter",
    "Ton aus / an",
    "Nächste Disc",
    "Spiel beenden",
};
}  // namespace

bool RommMenuUI::Zeigbar(int index) const
{
  // "Naechste Disc" nur bei mehrteiligen Spielen. Ein Eintrag, der beim
  // Druecken nichts tut, ist schlimmer als keiner - man haelt das Pad fuer
  // kaputt.
  if (static_cast<Eintrag>(index) == Eintrag::Disc)
    return m_disc_moeglich;
  return true;
}

void RommMenuUI::Hoch()
{
  const int anzahl = static_cast<int>(Eintrag::Anzahl);
  // Umlaufend, und ueber Verborgenes hinweg.
  for (int schritt = 0; schritt < anzahl; ++schritt)
  {
    m_index = (m_index + anzahl - 1) % anzahl;
    if (Zeigbar(m_index))
      return;
  }
}

void RommMenuUI::Runter()
{
  const int anzahl = static_cast<int>(Eintrag::Anzahl);
  for (int schritt = 0; schritt < anzahl; ++schritt)
  {
    m_index = (m_index + 1) % anzahl;
    if (Zeigbar(m_index))
      return;
  }
}

void RommMenuUI::Display()
{
  if (!m_offen)
    return;

  const float scale = ImGui::GetIO().DisplayFramebufferScale.x;
  const ImVec2 bild = ImGui::GetIO().DisplaySize;
  const float breite = FENSTER_BREITE * scale;

  ImGui::SetNextWindowPos(ImVec2((bild.x - breite) * 0.5f, bild.y * 0.25f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(breite, 0.0f), ImGuiCond_Always);
  ImGui::SetNextWindowBgAlpha(0.9f);

  if (!ImGui::Begin("RomM Arcade", nullptr,
                    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
                        ImGuiWindowFlags_NoFocusOnAppearing))
  {
    ImGui::End();
    return;
  }

  // Der Wert gehoert dazu: "Leiser" ohne Zahl sagt nicht, ob man am Anschlag
  // ist oder ob die Taste gar nicht ankommt.
  // Faellt der Eintrag unter dem Zeiger weg - etwa weil ein einteiliges
  // Spiel gestartet wurde -, wandert er auf den naechsten sichtbaren.
  if (!Zeigbar(m_index))
    Runter();

  const int lautstaerke = Config::Get(Config::MAIN_AUDIO_VOLUME);
  const bool stumm = Config::Get(Config::MAIN_AUDIO_MUTED);
  ImGui::Text("Lautstärke: %d %%%s", lautstaerke, stumm ? "  (stumm)" : "");
  ImGui::Separator();

  for (int i = 0; i < static_cast<int>(Eintrag::Anzahl); ++i)
  {
    if (!Zeigbar(i))
      continue;
    const bool gewaehlt = (i == m_index);
    // Selectable statt Text: ImGui hebt die Auswahl dann selbst hervor, in
    // den Farben des laufenden Stils.
    if (static_cast<Eintrag>(i) == Eintrag::Disc && m_disc_anzahl > 1)
    {
      // Sagen, was passieren wird, statt "Naechste Disc". Wer blind wechselt,
      // steht im offenen Discfach und weiss nicht, wie er zurueckkommt.
      const int ziel = (m_disc_aktuell % m_disc_anzahl) + 1;
      ImGui::Selectable(fmt::format("Disc {} einlegen  (jetzt {} von {})", ziel,
                                    m_disc_aktuell, m_disc_anzahl)
                            .c_str(),
                        gewaehlt);
      continue;
    }
    ImGui::Selectable(EINTRAEGE[i], gewaehlt);
  }

  ImGui::Separator();
  ImGui::TextDisabled("A wählt · B oder Guide schließt");
  ImGui::End();
}
