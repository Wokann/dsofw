#include "linked_list.h"

/* Each owner embeds its links at a fixed offset. / 同一链表的节点在对象内偏移相同。 */
static inline struct ListNode *Node(struct LinkedList *list, void *item)
{
    return (struct ListNode *)((char *)item + list->offset);
}

void InitLinkedList(struct LinkedList *list, int offset)
{
    list->head = 0;
    list->tail = 0;
    list->count = 0;
    list->offset = offset;
}

static void StartList(struct LinkedList *list, void *item)
{
    struct ListNode *node = Node(list, item);
    node->next = 0;
    node->prev = 0;
    list->head = item;
    list->tail = item;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    list->count++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    list->count = list->count + 1;
#endif
}

void AppendListItem(struct LinkedList *list, void *item)
{
    struct ListNode *node;
    if (!list->head) {
        StartList(list, item);
        return;
    }
    node = Node(list, item);
    node->prev = list->tail;
    node->next = 0;
    Node(list, list->tail)->next = item;
    list->tail = item;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    list->count++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    list->count = list->count + 1;
#endif
}

void PrependListItem(struct LinkedList *list, void *item)
{
    struct ListNode *node;
    if (!list->head) {
        StartList(list, item);
        return;
    }
    node = Node(list, item);
    node->prev = 0;
    node->next = list->head;
    Node(list, list->head)->prev = item;
    list->head = item;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    list->count++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    list->count = list->count + 1;
#endif
}

void InsertListItem(struct LinkedList *list, void *before, void *item)
{
    struct ListNode *node, *prev;
    if (!before) {
        AppendListItem(list, item);
        return;
    }
    if (before == list->head) {
        PrependListItem(list, item);
        return;
    }
    node = Node(list, item);
    prev = Node(list, Node(list, before)->prev);
    node->prev = Node(list, before)->prev;
    node->next = before;
    prev->next = item;
    Node(list, before)->prev = item;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    list->count++;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    list->count = list->count + 1;
#endif
}

void RemoveListItem(struct LinkedList *list, void *item)
{
    struct ListNode *node = Node(list, item);
    if (!node->prev)
        list->head = node->next;
    else
        Node(list, node->prev)->next = node->next;
    if (!node->next)
        list->tail = node->prev;
    else
        Node(list, node->next)->prev = node->prev;
    node->prev = 0;
    node->next = 0;
#if FW_REGION == INTL && FW_INTL_VERSION < 3
    list->count--;
#elif (FW_REGION == INTL && FW_INTL_VERSION >= 3) || FW_REGION == IQUE || FW_REGION == KOR
    list->count = list->count - 1;
#endif
}

void *NextListItem(struct LinkedList *list, void *item)
{
    return !item ? list->head : Node(list, item)->next;
}

void *PreviousListItem(struct LinkedList *list, void *item)
{
    return !item ? list->tail : Node(list, item)->prev;
}
