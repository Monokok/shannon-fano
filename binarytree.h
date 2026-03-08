#pragma once
template <class T>
struct Node
{
    T data;
    Node* left, * right;
};

template <class T>
class BinaryTree
{
protected:
    Node<T>* root; //указатель на корень дерева
public:
    BinaryTree()//конструктор инициализирует корень дерева
    {
        root = nullptr;
    }
    void DelTree(Node <T>* root)
    {
        if (root != nullptr)
        {
            DelTree(root->left);
            DelTree(root->right);
            delete root;
        }
    }
    ~BinaryTree() //деструктор удаляет дерево при удалении объекта
    {
        DelTree(root); //функция освобождает память, занимаемую узлами дерева
    }
    Node<T>* CreateNode(T data) //функция создает новый узел и инициализирует его, возвращает указатель на узел
    {
        Node<T>* ptr;
        ptr = new Node<T>;
        ptr->data = data;
        ptr->left = nullptr;
        ptr->right = nullptr;
        return ptr;
    }
    T* GetRoot() //функция возвращает указатель на корень дерева
    {
        return root;
    }
    virtual void CreateTree() = 0; //абстрактная функция создания дерева
};
