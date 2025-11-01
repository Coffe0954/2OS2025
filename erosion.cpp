#include <vector>
#include <iostream>
#include <pthread.h>
#include <algorithm>

using namespace std;

struct ThreadData {
    vector<vector<double>>* matrix;
    int K;
    int thread_id;
};

void* erosion_thread(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    vector<vector<double>>& matrix = *(data->matrix);
    int K = data->K;

    cout << "Erosion thread started (ID: " << pthread_self() << ")\n";
    
    int rows = matrix.size();
    int cols = matrix[0].size();

    for (int k = 0; k < K; k++) {
        vector<vector<double>> new_matrix(rows, vector<double>(cols));

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                double min_value = matrix[i][j];

                for (int ii = -1; ii <= 1; ii++) {
                    for (int jj = -1; jj <= 1; jj++) {
                        if (i + ii >= 0 && i + ii < rows && j + jj >= 0 && j + jj < cols) {
                            min_value = min(min_value, matrix[i + ii][j + jj]);
                        }
                    }
                }
                new_matrix[i][j] = min_value;
            }
        }
        matrix = new_matrix;
    }

    cout << "Erosion thread finished\n";
    pthread_exit(NULL);
}