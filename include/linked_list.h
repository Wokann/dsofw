#ifndef LINKED_LIST_H
#define LINKED_LIST_H

struct LinkedList {
    void *head, *tail;
    unsigned short count, offset;
};

struct ListNode {
    void *prev, *next;
};

void InitLinkedList(struct LinkedList *list, int offset);
void AppendListItem(struct LinkedList *list, void *item);
void PrependListItem(struct LinkedList *list, void *item);
void InsertListItem(struct LinkedList *list, void *before, void *item);
void RemoveListItem(struct LinkedList *list, void *item);
void *NextListItem(struct LinkedList *list, void *item);
void *PreviousListItem(struct LinkedList *list, void *item);

#endif
