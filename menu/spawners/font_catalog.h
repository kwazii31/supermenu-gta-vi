#pragma once

struct FontCatalogEntry {
    const char* name;
};

inline constexpr FontCatalogEntry fontCatalog[] = {
    {"Segoe UI"}, {"Segoe UI Black"}, {"Segoe UI Semibold"}, {"Segoe UI Variable"},
    {"Segoe Print"}, {"Segoe Script"}, {"Arial"}, {"Arial Black"}, {"Arial Narrow"},
    {"Bahnschrift"}, {"Bahnschrift Condensed"}, {"Bahnschrift SemiBold"},
    {"Calibri"}, {"Calibri Light"}, {"Cambria"}, {"Cambria Math"},
    {"Candara"}, {"Candara Light"}, {"Century"}, {"Century Gothic"},
    {"Comic Sans MS"}, {"Consolas"}, {"Constantia"}, {"Corbel"},
    {"Courier New"}, {"Franklin Gothic Medium"}, {"Garamond"}, {"Georgia"},
    {"Impact"}, {"Lucida Console"}, {"Lucida Sans"}, {"Lucida Sans Unicode"},
    {"Microsoft Sans Serif"}, {"Palatino Linotype"}, {"Rockwell"}, {"Tahoma"},
    {"Times New Roman"}, {"Trebuchet MS"}, {"Verdana"}, {"Aptos"},
    {"Aptos Display"}, {"Aptos Mono"}, {"Cascadia Code"}, {"Cascadia Mono"},
    {"Baskerville Old Face"}, {"Bell MT"}, {"Bodoni MT"}, {"Bodoni MT Condensed"},
    {"Book Antiqua"}, {"Bookman Old Style"}, {"Calisto MT"}, {"Centaur"},
    {"Charlemagne Std"}, {"Chiller"}, {"Copperplate Gothic Bold"},
    {"Copperplate Gothic Light"}, {"Ebrima"}, {"Elephant"}, {"Felix Titling"},
    {"Footlight MT Light"}, {"Freestyle Script"}, {"French Script MT"},
    {"Gigi"}, {"Gill Sans MT"}, {"Gill Sans MT Condensed"},
    {"Gill Sans Ultra Bold"}, {"Gloucester MT Extra Condensed"}, {"Goudy Old Style"},
    {"Goudy Stout"}, {"Harlow Solid Italic"}, {"Harrington"}, {"Informal Roman"},
    {"Jokerman"}, {"Juice ITC"}, {"Kristen ITC"}, {"Kunstler Script"},
    {"Magneto"}, {"Maiandra GD"}, {"Matura MT Script Capitals"}, {"Modern No. 20"},
    {"Mongolian Baiti"}, {"MV Boli"}, {"Niagara Engraved"}, {"Niagara Solid"},
    {"OCR A Extended"}, {"Old English Text MT"}, {"Onyx"}, {"Palace Script MT"},
    {"Papyrus"}, {"Perpetua"}, {"Perpetua Titling MT"}, {"Playbill"},
    {"Poor Richard"}, {"Pristina"}, {"Rage Italic"}, {"Ravie"},
    {"Rockwell Condensed"}, {"Rockwell Extra Bold"}, {"Sans Serif Collection"},
    {"Script MT Bold"}, {"Showcard Gothic"}, {"Snap ITC"}, {"Stencil"},
    {"Sylfaen"}, {"Tw Cen MT"}, {"Tw Cen MT Condensed"}, {"Viner Hand ITC"},
    {"Vivaldi"}, {"Vladimir Script"}, {"Wide Latin"}, {"Wingdings"},
    {"Wingdings 2"}, {"Wingdings 3"}, {"Webdings"}
};

inline constexpr int fontCatalogCount =
    sizeof(fontCatalog) / sizeof(fontCatalog[0]);
