#ifndef RAWMODEL_H
#define RAWMODEL_H

class RawModel {
private:
    int vaoID;
    int vertexCount;

public:
    RawModel(): vaoID(0), vertexCount(0) {}
    RawModel(int vaoID, int vertexCount): vaoID(vaoID), vertexCount(vertexCount) {}

    int getVaoID() const {
        return vaoID;
    }

    int getVertexCount() const {
        return vertexCount;
    }
};

#endif //RAWMODEL_H
