# MakoCode🐾

A standard for dense color barcodes, designed for long-term archiving on paper or film. The C++17 implementation is self-contained and links no external codec libraries; its LZMA codec sources are included in the repository.

Stubborn and dense as a Shiba, with no fluff. Lovingly named after my Shiba Inu, Mako 🐕, and about as silly as him.

## Sample Barcodes

The payload `makocode` encoded by regression fixtures 0001–0004 with metadata and no fiducials. The MA KO CO DE marker uses the fixed endpoint colors for each palette. Fixture 0000 remains the separate compact, marker-free q2 case. Each PNG is a preview linked to the copied PPM output:

<table>
  <tr><th>2 colors</th><th>4 colors</th><th>5 colors</th><th>8 colors</th></tr>
  <tr>
    <td><a href="images/0001_makocode_2_colors.ppm"><img alt="0001: metadata-enabled makocode encoding with 2 colors and no fiducials" src="images/0001_makocode_2_colors.png" width="192" style="image-rendering: pixelated; image-rendering: crisp-edges;"></a></td>
    <td><a href="images/0002_makocode_4_colors.ppm"><img alt="0002: makocode encoded with 4 colors" src="images/0002_makocode_4_colors.png" width="192" style="image-rendering: pixelated; image-rendering: crisp-edges;"></a></td>
    <td><a href="images/0003_makocode_5_colors.ppm"><img alt="0003: makocode encoded with 5 colors" src="images/0003_makocode_5_colors.png" width="192" style="image-rendering: pixelated; image-rendering: crisp-edges;"></a></td>
    <td><a href="images/0004_makocode_8_colors.ppm"><img alt="0004: makocode encoded with 8 colors" src="images/0004_makocode_8_colors.png" width="192" style="image-rendering: pixelated; image-rendering: crisp-edges;"></a></td>
  </tr>
</table>
