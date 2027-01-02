#include "numerics/boundary/TransmissiveBC.h"
void TransmissiveBC::apply(Field1D& field, double /* time */) const {
    const std::size_t physicalCells = field.numPhysicalCells();
    const std::size_t ng            = field.numGhostCells();

    if (ng == 0){
        return;
    }

    for (std::size_t g = 0; g < ng; ++g){
        field[g] = field[field.physicalIndex(0)];
    }

    for (std::size_t g = 0; g < ng; ++g){
        field[g + ng + physicalCells] = field[field.physicalIndex(physicalCells - 1)];
    }    
}