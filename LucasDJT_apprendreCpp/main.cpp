#include <iostream> // Bibliothèque iostream
#include <string> // Bibliothèque pour inclure la gestion des strings

using namespace std; // Récupère dans une certaine Bibliothèque

int main(){ // main
    int age(16); // Initialiser une variable age qui contient la valeur 16
    int& b(age);

    age = 10;

    b = 20;

    cout << age << endl;
    cout << b << endl;
}