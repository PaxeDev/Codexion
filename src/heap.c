/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:40 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/17 14:46:15 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static bool	is_higher_priority(t_heap_node a, t_heap_node b)
{
	if (a.priority != b.priority)
		return (a.priority < b.priority);
	return (a.arrival_seq < b.arrival_seq);
}

static void	sift_up(t_heap *heap, size_t idx)
{
	size_t		parent;
	t_heap_node	tmp;

	while (idx > 0)
	{
		parent = (idx - 1) / 2;
		if (is_higher_priority(heap->nodes[idx], heap->nodes[parent]))
		{
			tmp = heap->nodes[idx];
			heap->nodes[idx] = heap->nodes[parent];
			heap->nodes[parent] = tmp;
			idx = parent;
		}
		else
			break ;
	}
}

static void	sift_down(t_heap *heap, size_t idx)
{
	size_t		left;
	size_t		right;
	size_t		best;
	t_heap_node	tmp;

	while ((idx * 2 + 1) < heap->size)
	{
		right = idx * 2 + 2;
		left = idx * 2 + 1;
		best = left;
		if (right < heap->size
			&& is_higher_priority(heap->nodes[right], heap->nodes[left]))
			best = right;
		if (is_higher_priority(heap->nodes[best], heap->nodes[idx]))
		{
			tmp = heap->nodes[best];
			heap->nodes[best] = heap->nodes[idx];
			heap->nodes[idx] = tmp;
			idx = best;
		}
		else
			break ;
	}
}

bool	heap_push(t_heap *heap, t_heap_node node)
{
	if (heap->size >= heap->capacity)
		return (false);
	heap->nodes[heap->size] = node;
	sift_up(heap, heap->size);
	heap->size++;
	return (true);
}

bool	heap_remove_coder(t_heap *heap, size_t coder_id)
{
	size_t	i;

	if (!heap || heap->size == 0)
		return (false);
	i = 0;
	while (i < heap->size && heap->nodes[i].coder_id != coder_id)
		i++;
	if (i == heap->size)
		return (false);
	heap->size--;
	if (i < heap->size)
	{
		heap->nodes[i] = heap->nodes[heap->size];
		sift_up(heap, i);
		sift_down(heap, i);
	}
	return (true);
}
