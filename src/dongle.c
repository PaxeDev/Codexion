/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: olpachec <olpachec@student.42vienna.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 12:45:42 by olpachec          #+#    #+#             */
/*   Updated: 2026/11/19 16:38:03 by olpachec         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	release_dongle(t_dongle *dongle, long cooldown)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->is_taken = false;
	dongle->available_at = get_time_ms() + cooldown;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

// static t_heap_node	make_request_node(t_coder *coder, t_dongle *dongle)
// {
// 	t_heap_node	node;

// 	node.coder_id = coder->id;
// 	node.arrival_seq = dongle->next_seq++;
// 	if (coder->sim->scheduler == CDX_FIFO)
// 		node.priority = node.arrival_seq;
// 	if (coder->sim->scheduler == CDX_EDF)
// 	{
// 		pthread_mutex_lock(&coder->state_mutex);
// 		node.priority = coder->last_compile_start
// 			+ coder->sim->time_to_burnout;
// 		pthread_mutex_unlock(&coder->state_mutex);
// 	}
// 	return (node);
// }

// static void	wait_dongle_turn(t_coder *coder, t_dongle *dongle)
// {
// 	while (!is_sim_stopped(coder->sim) && (dongle->is_taken
// 			|| dongle->wait_queue.nodes[0].coder_id != coder->id))
// 		pthread_cond_wait(&dongle->cond, &dongle->mutex);
// }
static void	lock_neighborhood(t_coder *coder, t_dongle *skip, bool lock)
{
	size_t		i;
	size_t		n;
	t_dongle	*dongle;

	i = 0;
	n = coder->sim->num_coders;
	while (i < n)
	{
		dongle = &coder->sim->dongles[i];
		if (dongle != skip && (dongle == coder->left_dongle
				|| dongle == coder->right_dongle
				|| dongle == &coder->sim->dongles[(coder->id + n - 2) % n]
				|| dongle == &coder->sim->dongles[(coder->id + 1) % n]))
		{
			if (lock)
				pthread_mutex_lock(&dongle->mutex);
			else
				pthread_mutex_unlock(&dongle->mutex);
		}
		i++;
	}
}

static bool	is_dongle_ready(t_coder *coder, t_dongle *d, long now)
{
	t_coder		*other;
	t_dongle	*other_d;
	long		my_prio;

	if (d->is_taken || now < d->available_at || d->wait_queue.size == 0)
		return (false);
	if (d->wait_queue.nodes[0].coder_id == coder->id)
		return (true);
	if (coder->sim->scheduler == CDX_EDF)
	{
		pthread_mutex_lock(&coder->state_mutex);
		my_prio = coder->last_compile_start + coder->sim->time_to_burnout;
		pthread_mutex_unlock(&coder->state_mutex);
		if (d->wait_queue.nodes[0].priority < my_prio)
			return (false);
	}
	other = &coder->sim->coders[d->wait_queue.nodes[0].coder_id - 1];
	other_d = other->left_dongle;
	if (other_d == d)
		other_d = other->right_dongle;
	return (other_d->is_taken || now < other_d->available_at);
}

static void	wait_on_dongle(t_coder *coder, long now)
{
	t_dongle	*hold;
	long		wait_ms;

	hold = coder->left_dongle;
	if (is_dongle_ready(coder, hold, now))
		hold = coder->right_dongle;
	lock_neighborhood(coder, hold, false);
	if (!hold->is_taken && now < hold->available_at)
	{
		wait_ms = hold->available_at - now;
		pthread_mutex_unlock(&hold->mutex);
		precise_usleep(wait_ms, coder->sim);
	}
	else
	{
		pthread_cond_wait(&hold->cond, &hold->mutex);
		pthread_mutex_unlock(&hold->mutex);
	}
	lock_neighborhood(coder, NULL, true);
}

bool	acquire_both_dongles(t_coder *coder, t_heap_node req)
{
	long	now;

	lock_neighborhood(coder, NULL, true);
	heap_push(&coder->left_dongle->wait_queue, req);
	heap_push(&coder->right_dongle->wait_queue, req);
	while (!is_sim_stopped(coder->sim))
	{
		now = get_time_ms();
		if (is_dongle_ready(coder, coder->left_dongle, now)
			&& is_dongle_ready(coder, coder->right_dongle, now))
			break ;
		wait_on_dongle(coder, now);
	}
	heap_remove_coder(&coder->left_dongle->wait_queue, coder->id);
	heap_remove_coder(&coder->right_dongle->wait_queue, coder->id);
	if (!is_sim_stopped(coder->sim))
	{
		coder->left_dongle->is_taken = true;
		coder->right_dongle->is_taken = true;
	}
	lock_neighborhood(coder, NULL, false);
	return (!is_sim_stopped(coder->sim));
}

// bool	take_dongle(t_coder *coder, t_dongle *dongle)
// {
// 	long	wait_ms;

// 	if (is_sim_stopped(coder->sim))
// 		return (false);
// 	pthread_mutex_lock(&dongle->mutex);
// 	heap_push(&dongle->wait_queue, make_request_node(coder, dongle));
// 	wait_dongle_turn(coder, dongle);
// 	if (is_sim_stopped(coder->sim))
// 	{
// 		pthread_mutex_unlock(&dongle->mutex);
// 		return (false);
// 	}
// 	heap_remove_coder(&first->wait_queue, coder->id);
// 	heap_remove_coder(&second->wait_queue, coder->id)
// 	dongle->is_taken = true;
// 	wait_ms = dongle->available_at - get_time_ms();
// 	pthread_mutex_unlock(&dongle->mutex);
// 	if (wait_ms > 0)
// 		precise_usleep(wait_ms, coder->sim);
// 	if (is_sim_stopped(coder->sim))
// 		return (false);
// 	print_status(coder, "has taken a dongle", false);
// 	return (true);
// }
