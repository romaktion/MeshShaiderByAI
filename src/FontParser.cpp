// FontParser.cpp
// TTF Font Parsing and Outline Analysis Implementation
// 
// IMPORTANT: This code performs ANALYSIS only!
// - Extracts glyph outlines from TTF
// - Classifies segments as convex/concave
// - Does NOT generate final triangles
// - Mesh shader receives this data and generates geometry

#include "FontParser.h"
#include <fstream>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace FontParser
{
    // Big-endian reading helpers (TTF is big-endian)
    static uint16_t ReadU16BE(const uint8_t* data) {
        return (data[0] << 8) | data[1];
    }

    static int16_t ReadS16BE(const uint8_t* data) {
        return static_cast<int16_t>((data[0] << 8) | data[1]);
    }

    static uint32_t ReadU32BE(const uint8_t* data) {
        return (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
    }

    // TTF table directory entry
    struct TableEntry {
        char tag[5];
        uint32_t checksum;
        uint32_t offset;
        uint32_t length;
    };

    // Find a table in TTF file
    static bool FindTable(const std::vector<uint8_t>& data, const char* tag, uint32_t& offset, uint32_t& length)
    {
        if (data.size() < 12) return false;

        uint16_t numTables = ReadU16BE(&data[4]);
        
        for (uint16_t i = 0; i < numTables; i++)
        {
            size_t entryOffset = 12 + i * 16;
            if (entryOffset + 16 > data.size()) return false;

            if (memcmp(&data[entryOffset], tag, 4) == 0)
            {
                offset = ReadU32BE(&data[entryOffset + 8]);
                length = ReadU32BE(&data[entryOffset + 12]);
                return true;
            }
        }
        return false;
    }

    // Calculate 2D cross product (for turn direction)
    float CrossProduct2D(float ax, float ay, float bx, float by)
    {
        return ax * by - ay * bx;
    }

    // Determine if a turn at p1 (from p0 to p2) is convex
    // Depends on contour winding direction
    bool IsConvexTurn(float p0x, float p0y, float p1x, float p1y, float p2x, float p2y, bool clockwise)
    {
        float v1x = p1x - p0x;
        float v1y = p1y - p0y;
        float v2x = p2x - p1x;
        float v2y = p2y - p1y;
        
        float cross = CrossProduct2D(v1x, v1y, v2x, v2y);
        
        // For clockwise contours, negative cross = convex
        // For counter-clockwise, positive cross = convex
        return clockwise ? (cross < 0) : (cross > 0);
    }

    // Calculate signed area to determine winding direction
    static float CalculateSignedArea(const std::vector<OutlineSegment>& segments, uint32_t start, uint32_t end)
    {
        float area = 0.0f;
        for (uint32_t i = start; i < end; i++)
        {
            const auto& seg = segments[i];
            // Shoelace formula
            area += (seg.p1[0] - seg.p0[0]) * (seg.p1[1] + seg.p0[1]);
        }
        return area * 0.5f;
    }

    // Analyze glyph outline - classify convex/concave
    // This is TOPOLOGICAL ANALYSIS, not geometry generation!
    bool AnalyzeGlyphOutline(GlyphAnalysis& glyph)
    {
        if (glyph.segments.empty()) return true;

        // First pass: determine contour winding directions
        glyph.contourIsClockwise.resize(glyph.contourCount);
        
        uint32_t contourStart = 0;
        for (uint32_t c = 0; c < glyph.contourCount; c++)
        {
            // Find end of this contour
            uint32_t contourEnd = contourStart;
            while (contourEnd < glyph.segments.size() && 
                   glyph.segments[contourEnd].contourId == c)
            {
                contourEnd++;
            }
            
            // Calculate signed area to determine winding
            float area = CalculateSignedArea(glyph.segments, contourStart, contourEnd);
            glyph.contourIsClockwise[c] = (area < 0);  // Negative area = clockwise in screen coords
            
            glyph.contourStartIndices.push_back(contourStart);
            contourStart = contourEnd;
        }

        // Second pass: classify each segment's turn as convex or concave
        for (size_t i = 0; i < glyph.segments.size(); i++)
        {
            auto& seg = glyph.segments[i];
            uint32_t contour = seg.contourId;
            bool clockwise = glyph.contourIsClockwise[contour];

            // Find previous segment in same contour
            size_t prevIdx = i;
            if (i > 0 && glyph.segments[i - 1].contourId == contour)
            {
                prevIdx = i - 1;
            }
            else
            {
                // Wrap around to last segment of contour
                for (size_t j = glyph.segments.size() - 1; j > i; j--)
                {
                    if (glyph.segments[j].contourId == contour)
                    {
                        prevIdx = j;
                        break;
                    }
                }
            }

            if (prevIdx != i)
            {
                const auto& prevSeg = glyph.segments[prevIdx];
                
                // Classify the turn at the start of this segment
                bool convex = IsConvexTurn(
                    prevSeg.p0[0], prevSeg.p0[1],
                    seg.p0[0], seg.p0[1],
                    seg.p1[0], seg.p1[1],
                    clockwise
                );

                if (convex)
                    seg.flags |= SEGMENT_CONVEX;
                else
                    seg.flags |= SEGMENT_CONCAVE;
            }

            // For quadratic curves, also classify the curve itself
            if (seg.flags & SEGMENT_QUADRATIC)
            {
                // The control point determines if the curve bulges convex or concave
                float midX = (seg.p0[0] + seg.p2[0]) * 0.5f;
                float midY = (seg.p0[1] + seg.p2[1]) * 0.5f;
                
                // Vector from midpoint to control point
                float toCtrlX = seg.p1[0] - midX;
                float toCtrlY = seg.p1[1] - midY;
                
                // Vector along the segment
                float segDirX = seg.p2[0] - seg.p0[0];
                float segDirY = seg.p2[1] - seg.p0[1];
                
                // Perpendicular (to the left)
                float perpX = -segDirY;
                float perpY = segDirX;
                
                // Dot product to see which side the control point is on
                float dot = toCtrlX * perpX + toCtrlY * perpY;
                
                // Adjust based on winding
                bool curveConvex = clockwise ? (dot < 0) : (dot > 0);
                
                if (curveConvex)
                    seg.flags |= SEGMENT_CONVEX;
                else
                    seg.flags |= SEGMENT_CONCAVE;
            }
        }

        return true;
    }

    // Parse simple glyph (not compound)
    static bool ParseSimpleGlyph(const std::vector<uint8_t>& glyfData, uint32_t offset,
                                  int16_t numContours, GlyphAnalysis& glyph, float scale)
    {
        if (numContours <= 0) return true;  // Empty glyph

        size_t pos = offset;
        
        // Read contour end points
        std::vector<uint16_t> contourEnds(numContours);
        for (int16_t i = 0; i < numContours; i++)
        {
            if (pos + 2 > glyfData.size()) return false;
            contourEnds[i] = ReadU16BE(&glyfData[pos]);
            pos += 2;
        }

        uint16_t numPoints = contourEnds[numContours - 1] + 1;

        // Skip instructions
        if (pos + 2 > glyfData.size()) return false;
        uint16_t instructionLength = ReadU16BE(&glyfData[pos]);
        pos += 2 + instructionLength;

        // Read flags
        std::vector<uint8_t> flags(numPoints);
        for (uint16_t i = 0; i < numPoints; )
        {
            if (pos >= glyfData.size()) return false;
            uint8_t flag = glyfData[pos++];
            flags[i++] = flag;
            
            if (flag & 0x08)  // Repeat flag
            {
                if (pos >= glyfData.size()) return false;
                uint8_t repeatCount = glyfData[pos++];
                for (uint8_t r = 0; r < repeatCount && i < numPoints; r++)
                {
                    flags[i++] = flag;
                }
            }
        }

        // Read X coordinates
        std::vector<int16_t> xCoords(numPoints);
        int16_t x = 0;
        for (uint16_t i = 0; i < numPoints; i++)
        {
            uint8_t flag = flags[i];
            if (flag & 0x02)  // X is 1 byte
            {
                if (pos >= glyfData.size()) return false;
                uint8_t dx = glyfData[pos++];
                x += (flag & 0x10) ? dx : -dx;
            }
            else if (!(flag & 0x10))  // X is 2 bytes
            {
                if (pos + 2 > glyfData.size()) return false;
                x += ReadS16BE(&glyfData[pos]);
                pos += 2;
            }
            // else: same as previous
            xCoords[i] = x;
        }

        // Read Y coordinates
        std::vector<int16_t> yCoords(numPoints);
        int16_t y = 0;
        for (uint16_t i = 0; i < numPoints; i++)
        {
            uint8_t flag = flags[i];
            if (flag & 0x04)  // Y is 1 byte
            {
                if (pos >= glyfData.size()) return false;
                uint8_t dy = glyfData[pos++];
                y += (flag & 0x20) ? dy : -dy;
            }
            else if (!(flag & 0x20))  // Y is 2 bytes
            {
                if (pos + 2 > glyfData.size()) return false;
                y += ReadS16BE(&glyfData[pos]);
                pos += 2;
            }
            yCoords[i] = y;
        }

        // Convert points to segments with classification
        glyph.contourCount = numContours;
        uint16_t contourStart = 0;

        for (int16_t c = 0; c < numContours; c++)
        {
            uint16_t contourEnd = contourEnds[c];
            uint16_t contourLen = contourEnd - contourStart + 1;

            // Process points in this contour
            for (uint16_t i = contourStart; i <= contourEnd; i++)
            {
                uint16_t nextI = (i == contourEnd) ? contourStart : i + 1;
                
                bool onCurve = (flags[i] & 0x01) != 0;
                bool nextOnCurve = (flags[nextI] & 0x01) != 0;

                OutlineSegment seg = {};
                seg.contourId = c;
                seg.p0[0] = xCoords[i] * scale;
                seg.p0[1] = yCoords[i] * scale;

                if (i == contourStart)
                    seg.flags |= SEGMENT_CONTOUR_START;
                if (i == contourEnd)
                    seg.flags |= SEGMENT_CONTOUR_END;

                if (onCurve && nextOnCurve)
                {
                    // Linear segment
                    seg.flags |= SEGMENT_LINEAR;
                    seg.p1[0] = xCoords[nextI] * scale;
                    seg.p1[1] = yCoords[nextI] * scale;
                    glyph.segments.push_back(seg);
                }
                else if (onCurve && !nextOnCurve)
                {
                    // Start of quadratic curve
                    uint16_t nextNextI = (nextI == contourEnd) ? contourStart : nextI + 1;
                    bool nextNextOnCurve = (flags[nextNextI] & 0x01) != 0;

                    seg.flags |= SEGMENT_QUADRATIC;
                    seg.p1[0] = xCoords[nextI] * scale;  // Control point
                    seg.p1[1] = yCoords[nextI] * scale;

                    if (nextNextOnCurve)
                    {
                        seg.p2[0] = xCoords[nextNextI] * scale;
                        seg.p2[1] = yCoords[nextNextI] * scale;
                    }
                    else
                    {
                        // Implicit on-curve point between two off-curve points
                        seg.p2[0] = (xCoords[nextI] + xCoords[nextNextI]) * 0.5f * scale;
                        seg.p2[1] = (yCoords[nextI] + yCoords[nextNextI]) * 0.5f * scale;
                    }
                    glyph.segments.push_back(seg);
                }
                // Off-curve points handled as part of curves above
            }

            contourStart = contourEnd + 1;
        }

        // Perform convex/concave analysis
        AnalyzeGlyphOutline(glyph);

        return true;
    }

    // Main TTF parsing function
    bool ParseTTF(const std::string& filepath, FontAnalysis& outAnalysis, const std::wstring& requiredChars)
    {
        // Load file
        std::ifstream file(filepath, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            return false;
        }

        size_t fileSize = file.tellg();
        file.seekg(0);

        std::vector<uint8_t> data(fileSize);
        file.read(reinterpret_cast<char*>(data.data()), fileSize);
        file.close();

        // Find required tables
        uint32_t headOffset, headLength;
        uint32_t cmapOffset, cmapLength;
        uint32_t glyfOffset, glyfLength;
        uint32_t locaOffset, locaLength;
        uint32_t maxpOffset, maxpLength;
        uint32_t hheaOffset, hheaLength;
        uint32_t hmtxOffset, hmtxLength;

        if (!FindTable(data, "head", headOffset, headLength) ||
            !FindTable(data, "cmap", cmapOffset, cmapLength) ||
            !FindTable(data, "glyf", glyfOffset, glyfLength) ||
            !FindTable(data, "loca", locaOffset, locaLength) ||
            !FindTable(data, "maxp", maxpOffset, maxpLength))
        {
            return false;
        }

        bool hasHmtx = FindTable(data, "hhea", hheaOffset, hheaLength) &&
                       FindTable(data, "hmtx", hmtxOffset, hmtxLength);

        // Read head table
        if (headOffset + 54 > data.size()) return false;
        outAnalysis.unitsPerEm = ReadU16BE(&data[headOffset + 18]);
        int16_t indexToLocFormat = ReadS16BE(&data[headOffset + 50]);

        float scale = 1.0f / outAnalysis.unitsPerEm;

        // Read maxp table for numGlyphs
        if (maxpOffset + 6 > data.size()) return false;
        uint16_t numGlyphs = ReadU16BE(&data[maxpOffset + 4]);

        // Read hhea for numberOfHMetrics
        uint16_t numberOfHMetrics = numGlyphs;
        if (hasHmtx && hheaOffset + 36 <= data.size())
        {
            numberOfHMetrics = ReadU16BE(&data[hheaOffset + 34]);
        }

        // Find Unicode cmap subtable
        uint32_t cmapSubtableOffset = 0;
        {
            if (cmapOffset + 4 > data.size()) return false;
            uint16_t numCmapTables = ReadU16BE(&data[cmapOffset + 2]);
            
            for (uint16_t i = 0; i < numCmapTables; i++)
            {
                size_t entryPos = cmapOffset + 4 + i * 8;
                if (entryPos + 8 > data.size()) break;
                
                uint16_t platformId = ReadU16BE(&data[entryPos]);
                uint16_t encodingId = ReadU16BE(&data[entryPos + 2]);
                uint32_t subtableOffset = ReadU32BE(&data[entryPos + 4]);
                
                // Look for Unicode BMP (3,1) or (0,3)
                if ((platformId == 3 && encodingId == 1) || (platformId == 0 && encodingId == 3))
                {
                    cmapSubtableOffset = cmapOffset + subtableOffset;
                    break;
                }
            }
        }

        if (cmapSubtableOffset == 0) return false;

        // Parse cmap format 4 (most common for BMP)
        if (cmapSubtableOffset + 14 > data.size()) return false;
        uint16_t cmapFormat = ReadU16BE(&data[cmapSubtableOffset]);
        
        std::unordered_map<uint32_t, uint16_t> charToGlyph;

        if (cmapFormat == 4)
        {
            uint16_t segCountX2 = ReadU16BE(&data[cmapSubtableOffset + 6]);
            uint16_t segCount = segCountX2 / 2;

            size_t endCodePos = cmapSubtableOffset + 14;
            size_t startCodePos = endCodePos + segCountX2 + 2;
            size_t idDeltaPos = startCodePos + segCountX2;
            size_t idRangeOffsetPos = idDeltaPos + segCountX2;

            for (uint16_t i = 0; i < segCount; i++)
            {
                uint16_t endCode = ReadU16BE(&data[endCodePos + i * 2]);
                uint16_t startCode = ReadU16BE(&data[startCodePos + i * 2]);
                int16_t idDelta = ReadS16BE(&data[idDeltaPos + i * 2]);
                uint16_t idRangeOffset = ReadU16BE(&data[idRangeOffsetPos + i * 2]);

                for (uint32_t c = startCode; c <= endCode; c++)
                {
                    uint16_t glyphIndex;
                    if (idRangeOffset == 0)
                    {
                        glyphIndex = (c + idDelta) & 0xFFFF;
                    }
                    else
                    {
                        size_t glyphIdOffset = idRangeOffsetPos + i * 2 + idRangeOffset + (c - startCode) * 2;
                        if (glyphIdOffset + 2 <= data.size())
                        {
                            glyphIndex = ReadU16BE(&data[glyphIdOffset]);
                            if (glyphIndex != 0)
                                glyphIndex = (glyphIndex + idDelta) & 0xFFFF;
                        }
                        else
                        {
                            glyphIndex = 0;
                        }
                    }
                    charToGlyph[c] = glyphIndex;
                }
            }
        }

        // Parse glyphs for required characters
        for (wchar_t ch : requiredChars)
        {
            uint32_t unicode = static_cast<uint32_t>(ch);
            auto it = charToGlyph.find(unicode);
            if (it == charToGlyph.end()) continue;

            uint16_t glyphIndex = it->second;
            if (glyphIndex >= numGlyphs) continue;

            // Get glyph offset from loca table
            uint32_t glyphDataOffset, glyphDataEnd;
            if (indexToLocFormat == 0)
            {
                // Short format
                glyphDataOffset = ReadU16BE(&data[locaOffset + glyphIndex * 2]) * 2;
                glyphDataEnd = ReadU16BE(&data[locaOffset + (glyphIndex + 1) * 2]) * 2;
            }
            else
            {
                // Long format
                glyphDataOffset = ReadU32BE(&data[locaOffset + glyphIndex * 4]);
                glyphDataEnd = ReadU32BE(&data[locaOffset + (glyphIndex + 1) * 4]);
            }

            if (glyphDataOffset == glyphDataEnd)
            {
                // Empty glyph (like space)
                GlyphAnalysis glyph;
                glyph.unicode = unicode;
                glyph.contourCount = 0;
                outAnalysis.glyphs[unicode] = glyph;
                continue;
            }

            uint32_t actualGlyphOffset = glyfOffset + glyphDataOffset;
            if (actualGlyphOffset + 10 > data.size()) continue;

            // Read glyph header
            int16_t numberOfContours = ReadS16BE(&data[actualGlyphOffset]);
            int16_t xMin = ReadS16BE(&data[actualGlyphOffset + 2]);
            int16_t yMin = ReadS16BE(&data[actualGlyphOffset + 4]);
            int16_t xMax = ReadS16BE(&data[actualGlyphOffset + 6]);
            int16_t yMax = ReadS16BE(&data[actualGlyphOffset + 8]);

            GlyphAnalysis glyph;
            glyph.unicode = unicode;
            glyph.boundingBox[0] = xMin * scale;
            glyph.boundingBox[1] = yMin * scale;
            glyph.boundingBox[2] = xMax * scale;
            glyph.boundingBox[3] = yMax * scale;

            // Get advance width
            if (hasHmtx)
            {
                uint16_t metricIndex = (glyphIndex < numberOfHMetrics) ? glyphIndex : numberOfHMetrics - 1;
                glyph.advanceWidth = ReadU16BE(&data[hmtxOffset + metricIndex * 4]) * scale;
            }
            else
            {
                glyph.advanceWidth = (xMax - xMin) * scale;
            }

            if (numberOfContours >= 0)
            {
                // Simple glyph
                ParseSimpleGlyph(data, actualGlyphOffset + 10, numberOfContours, glyph, scale);
            }
            // Compound glyphs not implemented for simplicity

            outAnalysis.glyphs[unicode] = glyph;
        }

        return true;
    }
}

