#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <pthread.h>
#include <unistd.h>
#include <algorithm>

using namespace std;

struct ThreadData {
    vector<vector<double>>* matrix;
    int K;
    int thread_id;
};

void* erosion_thread(void* arg);
void* dilation_thread(void* arg);

void erosion_sequential(vector<vector<double>>& matrix, int K);
void dilation_sequential(vector<vector<double>>& matrix, int K);

void print(const vector<vector<double>>& matrix) {
    int rows = matrix.size();
    int cols = matrix[0].size();

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            cout << matrix[i][j] << " ";
        }
        cout << "\n";
    }
    cout << "\n";
}

//Эрозия
void erosion_sequential(vector<vector<double>>& matrix, int K) {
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
}

//Дилатация
void dilation_sequential(vector<vector<double>>& matrix, int K) {
    int rows = matrix.size();
    int cols = matrix[0].size();

    for (int k = 0; k < K; k++) {
        vector<vector<double>> new_matrix(rows, vector<double>(cols));

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                double max_value = matrix[i][j];

                for (int ii = -1; ii <= 1; ii++) {
                    for (int jj = -1; jj <= 1; jj++) {
                        if (i + ii >= 0 && i + ii < rows && j + jj >= 0 && j + jj < cols) {
                            max_value = max(max_value, matrix[i + ii][j + jj]);
                        }
                    }
                }
                new_matrix[i][j] = max_value;
            }
        }
        matrix = new_matrix;
    }
}

int get_available_processors() {
    return sysconf(_SC_NPROCESSORS_ONLN);
}

int main(int argc, char* argv[]) {
    
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <number_of_threads>" << "\n";
        return 1;
    }
    
    int max_threads = get_available_processors();
    cout << "Maximum available processors: " << max_threads << "\n";
    
    int requested_threads = atoi(argv[1]);
    if (requested_threads <= 0) {
        cout << "Invalid number of threads." << "\n";
        return 1;
    }

    int rows, cols;
    string filename;
    int K;
    
    cout << "Enter filename: ";
    cin >> filename;
    cout << "Enter number of filter applications: ";
    cin >> K;
    cout << "\n";

    ifstream input(filename);
    if (!input.is_open()) {
        cout << "Error opening file." << "\n";
        return 1;
    }
    
    input >> rows >> cols;
    vector<vector<double>> matrix(rows, vector<double>(cols));
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            input >> matrix[i][j];
        }
    }
    input.close();

    vector<vector<double>> erosion_matrix = matrix;
    vector<vector<double>> dilation_matrix = matrix;

    cout << "Matrix size: " << rows << "x" << cols << "\n";
    cout << "Filter applications: " << K << "\n";
    cout << "Using " << requested_threads << " thread(s)\n\n";

    chrono::microseconds execution_time(0);

    //ПОСЛЕДОВАТЕЛЬНАЯ
    if (requested_threads == 1) {
        auto start = chrono::steady_clock::now();
        
        erosion_sequential(erosion_matrix, K);
        dilation_sequential(dilation_matrix, K);
        
        auto end = chrono::steady_clock::now();
        execution_time = chrono::duration_cast<chrono::microseconds>(end - start);
        
        cout << "=== SEQUENTIAL EXECUTION ===\n";
        cout << "Execution time: " << execution_time.count() << " microseconds\n";
    }
    //ПАРАЛЛЕЛЬНАЯ
    else {
        auto start = chrono::steady_clock::now();
        
        pthread_t erosion_tid, dilation_tid;
        
        ThreadData erosion_data{&erosion_matrix, K, 1};
        ThreadData dilation_data{&dilation_matrix, K, 2};
        
        //потоки для эрозии и дилатации
        int result1 = pthread_create(&erosion_tid, NULL, erosion_thread, &erosion_data);
        int result2 = pthread_create(&dilation_tid, NULL, dilation_thread, &dilation_data);
        
        if (result1 != 0 || result2 != 0) {
            cout << "Error creating threads!" << "\n";
            return 1;
        }
        
        //завершение потоков
        pthread_join(erosion_tid, NULL);
        pthread_join(dilation_tid, NULL);
        
        auto end = chrono::steady_clock::now();
        execution_time = chrono::duration_cast<chrono::microseconds>(end - start);
        
        cout << "=== PARALLEL EXECUTION ===\n";
        cout << "Execution time: " << execution_time.count() << " microseconds\n";
        cout << "Number of worker threads: 2\n";
    }

    cout << "\n=== RESULTS ===\n";
    cout << "Matrix after " << K << " erosion filter applications: " << "\n";
    print(erosion_matrix);

    cout << "Matrix after " << K << " dilation filter applications: " << "\n";
    print(dilation_matrix);

    return 0;
}