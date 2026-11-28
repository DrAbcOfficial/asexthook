#pragma once
#include <vector>

#include "CASBaseObject.h"
#include "CASSQLItem.h"

class CBinaryStringBuilder;
class CASSQLGrid : public CASBaseGCObject
{
public:
    //Only for c++ not expose to as
    CASSQLGrid();
    ~CASSQLGrid();
    static CASSQLGrid* Factory(size_t row, size_t column);
    void               Set(size_t row, size_t column, CASSQLItem* pItem);
    //Angel Scripts
    CASSQLItem* Get(uint32_t row, uint32_t column);
    CASSQLItem* opIndex(uint32_t row, uint32_t column);
    uint32_t    Rows();
    uint32_t    Columns();

    // GC methods
    virtual void EnumReferences(asIScriptEngine* engine) override;
    virtual void ReleaseReferences(asIScriptEngine* engine) override;

private:
    std::vector<std::vector<CASSQLItem*>> m_aryData;
    size_t                                m_iRow;
    size_t                                m_iColumn;
};