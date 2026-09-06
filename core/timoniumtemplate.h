/**
 * @file timoniumtemplate.h
 * @brief Per-size binary templates for the timonium (resource) patch XML.
 */

#ifndef TIMONIUMTEMPLATE_H
#define TIMONIUMTEMPLATE_H

#include <QString>

/**
 * @brief The pre-baked terrain data for one deposit size.
 *
 * Copied verbatim from the MATLAB `getResourceData` (which took it 1:1 from the
 * game). The base64 blobs keep their exact internal line breaks. @ref patchWidth
 * and @ref patchHeight are in game coordinates.
 */
struct TimoniumTemplate
{
    int size;               /**< Deposit size, 3-12. */
    int patchWidth;         /**< Patch width in game coordinates. */
    int patchHeight;        /**< Patch height in game coordinates. */

    int cornerNum;          /**< CORNER_VERTS @c num. */
    int cornerBuffSize;     /**< CORNER_VERTS @c compressed_buff_size. */
    int cornerSize;         /**< CORNER_VERTS @c size. */
    QString cornerVerts;    /**< CORNER_VERTS base64 payload. */

    int centerNum;          /**< CENTER_VERT_COLORS @c num. */
    int centerBuffSize;     /**< CENTER_VERT_COLORS @c compressed_buff_size. */
    int centerSize;         /**< CENTER_VERT_COLORS @c size. */
    QString centerVerts;    /**< CENTER_VERT_COLORS base64 payload. */

    int baseNum;            /**< TERRAIN_BASETYPES @c num. */
    int baseBuffSize;       /**< TERRAIN_BASETYPES @c compressed_buff_size. */
    int baseSize;           /**< TERRAIN_BASETYPES @c size. */
    QString baseTypes;      /**< TERRAIN_BASETYPES base64 payload. */

    int tcoordNum;          /**< TCOORD_CODES @c num. */
    int tcoordBuffSize;     /**< TCOORD_CODES @c compressed_buff_size. */
    int tcoordSize;         /**< TCOORD_CODES @c size. */
    QString tcoordCodes;    /**< TCOORD_CODES base64 payload. */

    int wcoordNum;          /**< WCOORD_CODES @c num. */
    int wcoordBuffSize;     /**< WCOORD_CODES @c compressed_buff_size. */
    int wcoordSize;         /**< WCOORD_CODES @c size. */
    QString wcoordCodes;    /**< WCOORD_CODES base64 payload. */
};

/**
 * @brief Access to the built-in timonium templates.
 */
namespace TimoniumTemplates {

/**
 * @brief The template for a given deposit size.
 * @param[in] size Deposit size.
 * @return Pointer to the template, or nullptr when @p size is outside 3-12.
 */
const TimoniumTemplate *forSize(int size);

}  // namespace TimoniumTemplates

#endif // TIMONIUMTEMPLATE_H
