# MakoCode🐾

A standard for dense color barcodes, designed for long-term archiving on paper or film. The C++17 implementation is self-contained and links no external codec libraries; its LZMA codec sources are included in the repository.

Stubborn and dense as a Shiba, with no fluff. Lovingly named after my Shiba Inu, Mako 🐕, and about as silly as him.

## Sample Barcodes

The payload `makocode` encoded by regression fixtures 0001–0004 with metadata and no fiducials. The MA KO CO DE marker uses the fixed endpoint colors for each palette. Fixture 0000 remains the separate compact, marker-free q2 case. Each sample PNG is a preview linked to the copied PPM output:

<table>
  <tr><th>Payload</th><th>2 colors</th><th>4 colors</th><th>5 colors</th><th>8 colors</th></tr>
  <tr>
    <td align="center">makocode</td>
    <td align="center"><a href="images/0001_makocode_2_colors.ppm"><img alt="0001: metadata-enabled makocode encoding with 2 colors and no fiducials" src="images/0001_makocode_2_colors_preview.png" width="192"></a></td>
    <td align="center"><a href="images/0002_makocode_4_colors.ppm"><img alt="0002: makocode encoded with 4 colors" src="images/0002_makocode_4_colors_preview.png" width="192"></a></td>
    <td align="center"><a href="images/0003_makocode_5_colors.ppm"><img alt="0003: makocode encoded with 5 colors" src="images/0003_makocode_5_colors_preview.png" width="192"></a></td>
    <td align="center"><a href="images/0004_makocode_8_colors.ppm"><img alt="0004: makocode encoded with 8 colors" src="images/0004_makocode_8_colors_preview.png" width="192"></a></td>
  </tr>
  <tr>
    <td align="center">makocode's source code</td>
    <td align="center"><img alt="Barcode encoding src/ with 2 colors" src="images/src_barcode_2_colors.png"></td>
    <td align="center"><img alt="Barcode encoding src/ with 4 colors" src="images/src_barcode_4_colors.png"></td>
    <td align="center"><img alt="Barcode encoding src/ with 5 colors" src="images/src_barcode_5_colors.png"></td>
    <td align="center"><img alt="Barcode encoding src/ with 8 colors" src="images/src_barcode_8_colors.png"></td>
  </tr>
</table>
